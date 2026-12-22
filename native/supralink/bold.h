#ifndef SUPRALINK_BOLD_H
#define SUPRALINK_BOLD_H
namespace readout {
struct Row { unsigned width,height,align,face; };
struct Face { int height,unit,limit,baseline,aspect; };
struct Glyph { unsigned offset,width; };
#include "readout_atlas.inc"

inline int panelX(int x) { return (1280*x+586)/1172; }
inline int panelY(int y) { return (480*y+223)/446; }

// A run is laid out in hundredths of a digit, including a 15% gap.
// Round cumulative positions, so fractional advances never accumulate drift.
struct Run {
    const Glyph* atlas;
    int count, width, height, ascent, units, gap;
    unsigned char ids[48];
    int ends[48];
    Run(const char* text,int size,bool numeric,int aspect=108):
        count(0),width(0),units(0),gap(numeric?15:0) {
        const char* symbols=numeric?digits:labels;
        if(numeric) {
            unsigned i=0;
            while(i+1<sizeof heights && heights[i]+heights[i+1]<2*size) ++i;
            ascent=heights[i];
            height=ascent+(ascent*12+50)/100;
            atlas=numbers[i];
        } else {
            ascent=size<10?10:size>32?32:size;
            height=(5*ascent+2)/4;
            atlas=letters[ascent-10];
        }
        for(;*text;++text) {
            int id=0;
            while(symbols[id] && symbols[id]!=*text) ++id;
            if(!symbols[id] || count==int(sizeof ids)) { count=-1; return; }
            ids[count]=id;
            units+=numeric?advance[id]:atlas[id].width;
            ends[count++]=units;
            if(text[1]) units+=gap;
        }
        width=numeric?(units*ascent*aspect+5000)/10000:units;
    }
    // shade=0 writes an alpha mask for Home. Otherwise write the topic
    // palette's 16 coverage levels, leaving the background intact.
    int paint(unsigned char* dst,int stride,int x,int base,int limit,int band=0,int shade=0) const {
        const int w=width<limit?width:limit;
        if(w<=0 || count<=0) return 0;
        for(int n=0;n<count;++n) {
            const Glyph& g=atlas[ids[n]];
            const int end=(ends[n]*w+units/2)/units;
            const int left=n?((ends[n-1]+gap)*w+units/2)/units:0;
            const int cols=end-left;
            if(cols<=0) continue;
            const unsigned char* src=masks+g.offset;
            unsigned char* out=dst+(base-ascent)*stride+x+left;
            // Fixed-point pixel centres for the occasional compressed run.
            const int step=(g.width<<8)/cols;
            const char symbol=(gap?digits:labels)[ids[n]];
            const bool descender=symbol==',' || symbol=='g' || symbol=='p' || symbol=='q' || symbol=='y';
            const int rows=descender?height:ascent;
            for(int y=0;y<rows;++y,src+=g.width) {
                if(y) out+=stride;
                int u=(step-256)/2;
                for(int i=0;i<cols;++i,u+=step) {
                    int j=u>0?u>>8:0;
                    int a=src[j];
                    if(u>0 && j+1<int(g.width)) a+=((int(src[j+1])-a)*(u&255)+128)>>8;
                    if(!shade) out[i]=a;
                    else if(a>=12) {
                        int level=((a+15)/16)*shade/16;
                        out[i]=144+16*band+(level?level:1);
                    }
                }
            }
        }
        return w;
    }
};
}
#endif
