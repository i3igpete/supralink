#ifndef SUPRALINK_BOLD_H
#define SUPRALINK_BOLD_H
namespace readout {
struct Row { unsigned width,height,align,face; };
struct Face { int height,unit,limit,baseline,aspect; };
struct Glyph { unsigned offset,width; };
#include "readout_atlas.inc"

inline int panelX(int x) { return (1280*x+586)/1172; }
inline int panelY(int y) { return (480*y+223)/446; }

// Only the UI thread writes the preference. The plugin invalidates all
// cached text and topic layers when this selection changes.
inline bool& selectedBold() { static bool enabled=false; return enabled; }
inline void setBold(bool enabled) { selectedBold()=enabled; }
inline bool boldEnabled() { return selectedBold(); }

enum Typeface { Label, Custom, Standard, TireTemperature };

// A run is laid out in hundredths of a digit, including a 15% gap.
// Round cumulative positions, so fractional advances never accumulate drift.
struct Run {
    const Glyph* atlas;
    const char* symbols;
    int count, width, height, ascent, units, gap;
    // Also accommodate full connection notices on the driving pages.
    unsigned char ids[80];
    int ends[80];
    Run(const char* text,int size,Typeface face,int aspect=108):
        count(0),width(0),units(0),gap(face==Custom?15:0) {
        symbols=face==Custom?digits:face==Label?labels:standardSymbols;
        if(face==Custom) {
            unsigned i=0;
            while(i+1<sizeof heights && heights[i]+heights[i+1]<2*size) ++i;
            ascent=heights[i];
            height=ascent+(ascent*12+50)/100;
            atlas=numbers[i];
        } else if(face==Standard || face==TireTemperature) {
            unsigned i=0;
            while(i+1<sizeof standardSizes && standardSizes[i+1]<=size) ++i;
            ascent=standardSizes[i];
            height=(5*ascent+2)/4;
            // Regular Arial is only needed for the two tire temperature sizes.
            if(face==TireTemperature && (ascent==25 || ascent==27))
                i=sizeof standardSizes+(ascent==27);
            atlas=standard[i];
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
            units+=face==Custom?advance[id]:atlas[id].width;
            ends[count++]=units;
            if(text[1]) units+=gap;
        }
        width=face==Custom?(units*ascent*aspect+5000)/10000:units;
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
            // A held Home reading can move the glyph mask's blank top
            // margin above the tile. Start at the first in-bounds row.
            const int first=ascent>base?ascent-base:0;
            const unsigned char* src=masks+g.offset+first*g.width;
            unsigned char* out=dst+(base-ascent+first)*stride+x+left;
            // Fixed-point pixel centres for the occasional compressed run.
            const int step=(g.width<<8)/cols;
            const char symbol=symbols[ids[n]];
            const bool descender=symbol==',' || symbol=='g' || symbol=='p' || symbol=='q' || symbol=='y';
            const int rows=descender?height:ascent;
            for(int y=first;y<rows;++y,src+=g.width) {
                if(y>first) out+=stride;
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
