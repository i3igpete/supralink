#ifndef SUPRALINK_BOOST_ARC_H
#define SUPRALINK_BOOST_ARC_H
#include "readout.h"

namespace boost_arc {
enum { WIDTH=358, HEIGHT=337, PANEL_W=391, PANEL_H=363, BLUE=0x00b6ff };
// sin(degrees) * 16384 for a quadrant. No trigonometry on the UI thread.
static const unsigned short sine[]={
    0,286,572,857,1143,1428,1713,1997,2280,2563,2845,3126,
    3406,3686,3964,4240,4516,4790,5063,5334,5604,5872,6138,6402,
    6664,6924,7182,7438,7692,7943,8192,8438,8682,8923,9162,9397,
    9630,9860,10087,10311,10531,10749,10963,11174,11381,11585,11786,11982,
    12176,12365,12551,12733,12911,13085,13255,13421,13583,13741,13894,14044,
    14189,14330,14466,14598,14726,14849,14968,15082,15191,15296,15396,15491,
    15582,15668,15749,15826,15897,15964,16026,16083,16135,16182,16225,16262,
    16294,16322,16344,16362,16374,16382,16384
};

struct Renderer {
    unsigned char raw[(PANEL_W+1)*PANEL_H], png[(WIDTH+1)*HEIGHT+2048];
    int width,height,lastMilliDegree;
    Renderer():width(0),height(0),lastMilliDegree(-2) {}

    bool renderPsi(bool valid,double psi,bool panel=false) {
        if(!valid || !__builtin_isfinite(psi)) return render(-1,panel);
        // The dial spans -1 to +2 bar. Anchor the 0.05 PSI grid at zero
        // and keep both exact stops, which fall just outside the grid.
        if(psi<=-14.5038) return render(0,panel);
        if(psi>=29.0076) return render(270,panel);
        const int ticks=int(psi*20+(psi<0?-0.5:0.5));
        return renderMilliDegrees(int(90000.5+ticks*(90000.0/(20*14.5038))),panel);
    }

    bool render(int degree,bool panel=false) {
        return renderMilliDegrees(degree<0 || degree>270?-1:degree*1000,panel);
    }

private:
    // Interpolate the two neighboring Q14 samples within one quadrant.
    static int sinMilliDegrees(int angle) {
        const int index=angle/1000, fraction=angle%1000;
        if(!fraction) return sine[index];
        return sine[index]+((sine[index+1]-sine[index])*fraction+500)/1000;
    }
    bool renderMilliDegrees(int position,bool panel) {
        const int w=panel?PANEL_W:WIDTH;
        if(position==lastMilliDegree && width==w) return false;
        lastMilliDegree=position;
        width=w;
        height=panel?PANEL_H:HEIGHT;
        memset(raw,0,(width+1)*height);
        if(position<0 || position==90000) return true;

        // Coordinates in 1/64 RHMI pixels, sampled at the destination pixel
        // centres. Intersect the 18 px ring with the two flat end planes.
        const bool vacuum=position<90000;
        const int sweep=vacuum?90000-position:position-90000;
        const int angle=sweep>90000?180000-sweep:sweep;
        const int cosine=sinMilliDegrees(90000-angle);
        const int dx=sweep>90000?cosine:-cosine;
        const int dy=sinMilliDegrees(angle);
        const int inner=144*64, outer=162*64;
        int lo=0, hi=0;
        for(int row=0;row<height;++row) {
            const int y=(2*row+1)*32*HEIGHT/height-168*64;
            const int v=vacuum?y:-y;
            if(v<=-32 || v>outer+32) continue;
            // Only visit the two short spans that can contain ink.
            const int yy=v*v;
            while(hi<width/2 && radius2(hi)+yy<(outer+32)*(outer+32)) ++hi;
            while(hi && radius2(hi-1)+yy>=(outer+32)*(outer+32)) --hi;
            while(lo<hi && radius2(lo)+yy<(inner-32)*(inner-32)) ++lo;
            while(lo && radius2(lo-1)+yy>=(inner-32)*(inner-32)) --lo;
            for(int side=-1;side<=1;side+=2) {
                if(side>0 && sweep<90000) continue;
                for(int i=lo;i<hi;++i) {
                    const int col=side<0?width/2-1-i:(width+1)/2+i;
                    paint(row,col,v,dx,dy,inner,outer);
                }
            }
            if(width%2 && !lo) paint(row,width/2,v,dx,dy,inner,outer);
        }
        return true;
    }
    int radius2(int i) const {
        const int x=((2*i+1+width%2)*32*WIDTH+width/2)/width;
        return x*x;
    }
    void paint(int row,int col,int v,int dx,int dy,int inner,int outer) {
        const int x=((2*col+1)*32*WIDTH+width/2)/width-179*64;
        // Signed distance to the end ray. Near either circular edge use
        // (r^2 - R^2)/(2R) to avoid a square root.
        int coverage=32+(v*dx-x*dy)/16384;
        if(coverage>32+v) coverage=32+v;
        const int rr=x*x+v*v;
        const int a=32+(rr-inner*inner)/(2*inner);
        const int b=32+(outer*outer-rr)/(2*outer);
        if(coverage>a) coverage=a;
        if(coverage>b) coverage=b;
        if(coverage>0) raw[row*(width+1)+1+col]=coverage>=64?255:coverage*4;
    }
public:
    unsigned encode() {
        static const unsigned char signature[]={137,80,78,71,13,10,26,10};
        if(width!=WIDTH) return 0;
        unsigned char header[13]={0},alpha[256],palette[768];
        for(int i=0;i<256;++i) {
            alpha[i]=i;
            palette[3*i]=BLUE>>16;
            palette[3*i+1]=(BLUE>>8)&255;
            palette[3*i+2]=BLUE&255;
        }
        readout::word(header,WIDTH); readout::word(header+4,HEIGHT);
        header[8]=8; header[9]=3;
        memcpy(png,signature,sizeof signature);
        unsigned char *p=readout::chunk(png+8,"IHDR",header,sizeof header);
        p=readout::chunk(p,"PLTE",palette,sizeof palette);
        p=readout::chunk(p,"tRNS",alpha,sizeof alpha);
        unsigned long capacity=sizeof png-(p-png)-24;
        if(compress2(p+8,&capacity,raw,(WIDTH+1)*HEIGHT,1)) return 0;
        p=readout::chunk(p,"IDAT",p+8,capacity);
        return readout::chunk(p,"IEND",0,0)-png;
    }
};
}
#endif
