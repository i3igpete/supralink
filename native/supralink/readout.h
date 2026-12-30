#ifndef SUPRALINK_READOUT_H
#define SUPRALINK_READOUT_H
extern "C" {
void *memcpy(void*,const void*,__SIZE_TYPE__);
void *memset(void*,int,__SIZE_TYPE__);
unsigned long crc32(unsigned long,const unsigned char*,unsigned);
int compress2(unsigned char*,unsigned long*,const unsigned char*,unsigned long,int);
}
#include "bold.h"
namespace readout {
static const unsigned colors[]={0x97aab4,0x00a9fa,0x00f53a,0xffc51b,0xff393e,0xfafafa};
// Test the formatted digits so the result follows the active unit and precision.
static inline const char* unsignedZero(const char* text) {
    if(text[0]!='-' || text[1]!='0') return text;
    const char* p=text+2;
    while(*p=='0' || *p=='.') ++p;
    return (*p>='1' && *p<='9')?text:text+1;
}
static void word(unsigned char *p,unsigned v) {
    p[0]=v>>24; p[1]=v>>16; p[2]=v>>8; p[3]=v;
}
static unsigned char *chunk(unsigned char *p,const char *name,const unsigned char *data,unsigned size) {
    word(p,size); memcpy(p+4,name,4);
    if(size && data!=p+8) memcpy(p+8,data,size);
    word(p+8+size,crc32(0,p+4,size+4));
    return p+12+size;
}
struct Renderer {
    unsigned char pixels[24000], png[26000];
    int width,height;
    unsigned rasterize(unsigned index,const char *text,unsigned band,bool stale=false,bool panel=false) {
        if(index>=sizeof rows/sizeof rows[0] || band>=sizeof colors/sizeof colors[0]) return 0;
        const Row& row=rows[index];
        const Face& face=faces[row.face];
        width=panel?panelX(row.width):row.width;
        height=panel?panelY(row.height):row.height;
        const int stride=width+1, length=stride*height;
        if(length>int(sizeof pixels)) return 0;
        memset(pixels,0,length);
        text=unsignedZero(text);
        char value[24];
        int count=0;
        while((*text>='0' && *text<='9') || *text=='-' || *text=='.') {
            if(count==23) return 0;
            value[count++]=*text++;
        }
        value[count]=0;
        const bool spaced=*text==' ';
        if(spaced) ++text;
        if(!count && *text && index!=19) return 0;
        int limit=index==19?width:panel?panelX(face.limit):face.limit;
        int cap=panel?panelY(face.height):face.height;
        int base=panel?panelY(face.baseline):face.baseline;
        int size=panel?panelY(face.unit):face.unit;
        // Standard keeps the original per-tile Arial sizes. Use the full
        // width except on the dial, where the scale labels flank the value.
        const bool original=!boldEnabled() && index!=19;
        const Typeface faceType=row.face==5?TireTemperature:Standard;
        if(original) {
            static const int sizes[]={56,30,52,33,29,25,44,12};
            cap=size=panel?panelY(sizes[row.face]):sizes[row.face];
            base=row.face==0?(panel?panelY(57):57):base;
            if(index!=0) limit=width;
        } else if(row.face==4) {
            cap-=2; // Smaller tire pressures beside the temperature and color tile.
        }
        const int nominalCap=cap;
        const bool tire=row.face==4 || row.face==5;
        const int tagSize=(panel?15:14)-(row.face==5?2:0);
        if(stale) {
            // Standard digits and units share a baseline and have blank
            // space above the capitals. Only custom digits fill the mask.
            base=height-tagSize-(tire?0:2);
            if(!original && cap>base) cap=base;
        }
        const Run number(value,cap,original?faceType:Custom,face.aspect);
        const Run unit(text,size,original?faceType:Label);
        if(number.count<0 || unit.count<0) return 0;
        const int gap=original?(spaced?size*28/100:0):
                      count && *text?(*text=='%'?1:spaced?8:4):0;
        const int tail=unit.width>limit?limit:unit.width;
        const int available=limit-tail-gap;
        // Align the entire field once, then grow the number to the left.
        // A nominal three digits covers temperatures, including a minus sign.
        // Tire pressure and pedal percentages also need a decimal point.
        int field=number.width;
        if(count && *text && row.align!=2) {
            const char* sample=row.face==4 || row.face==7?"88.8":"888";
            field=Run(sample,nominalCap,original?faceType:Custom,face.aspect).width;
        }
        if(field>available) field=available;
        const int used=number.width<field?number.width:field;
        const int end=(width-field-tail-gap)*row.align/2+field;
        const int x=end-used;
        // Home fields have no descenders. The renderer paints through
        // the baseline only. Reject unexpected text that could extend below it.
        if(count && (used<=0 || (!original && number.ascent>base))) return 0;
        for(const char* p=text;*p;++p)
            if(*p==',' || *p=='g' || *p=='p' || *p=='q' || *p=='y') return 0;
        number.paint(pixels+1,stride,x,base,used);
        unit.paint(pixels+1,stride,end+gap,base,tail);
        if(stale) {
            const Run tag("STALE",tagSize,Label);
            const int left=(width-tag.width)*row.align/2;
            tag.paint(pixels+1,stride,left,height-(tire?1:tag.height-tag.ascent),tag.width);
        }
        return length;
    }
    unsigned encode(unsigned,unsigned length,unsigned band) {
        // An indexed PNG uses the same antialiased font mask for every temperature color.
        unsigned char header[13]={0}, palette[768],alpha[256];
        word(header,width); word(header+4,height); header[8]=8; header[9]=3;
        unsigned color=colors[band];
        for(unsigned shade=0;shade<256;++shade) {
            alpha[shade]=shade;
            for(unsigned channel=0;channel<3;++channel)
                palette[shade*3+channel]=color>>(16-channel*8);
        }
        static const unsigned char signature[]={137,80,78,71,13,10,26,10};
        memcpy(png,signature,8);
        unsigned char *p=chunk(png+8,"IHDR",header,13);
        p=chunk(p,"PLTE",palette,sizeof palette);
        p=chunk(p,"tRNS",alpha,sizeof alpha);
        unsigned long capacity=sizeof png-(p-png)-24;
        if(compress2(p+8,&capacity,pixels,length,1)!=0) return 0;
        p=chunk(p,"IDAT",p+8,capacity);
        return chunk(p,"IEND",0,0)-png;
    }
    unsigned draw(unsigned index,const char *text,unsigned band,bool stale=false) {
        const unsigned length=rasterize(index,text,band,stale);
        return length?encode(index,length,band):0;
    }
};
}
#endif
