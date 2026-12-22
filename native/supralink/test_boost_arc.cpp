#include <cassert>
#include <cmath>
#include <cstring>
#include <zlib.h>
#include "boost_arc.h"
#include "boost_peak.h"

static boost_arc::Renderer arc;
static unsigned char prior[(boost_arc::WIDTH+1)*boost_arc::HEIGHT];
static bool painted(int x,int y) {
    return arc.raw[y*(boost_arc::WIDTH+1)+1+x]!=0;
}
static unsigned word(const unsigned char *p) {
    return (unsigned(p[0])<<24)|(p[1]<<16)|(p[2]<<8)|p[3];
}
static void check_png() {
    const unsigned size=arc.encode();
    assert(size>8 && !memcmp(arc.png,"\x89PNG\r\n\x1a\n",8));
    unsigned char decoded[sizeof prior];
    bool gotIDAT=false, gotPalette=false, gotTransparency=false;
    unsigned offset=8;
    while(offset+12<=size) {
        const unsigned n=word(arc.png+offset);
        assert(n<=size-offset-12);
        const unsigned char *type=arc.png+offset+4, *data=type+4;
        assert(word(data+n)==crc32(0,type,n+4));
        if(!memcmp(type,"IHDR",4)) {
            assert(n==13 && word(data)==358 && word(data+4)==337 && data[8]==8 && data[9]==3);
        } else if(!memcmp(type,"IDAT",4)) {
            unsigned long length=sizeof decoded;
            assert(uncompress(decoded,&length,data,n)==Z_OK && length==sizeof decoded);
            assert(!memcmp(decoded,arc.raw,length));
            gotIDAT=true;
        } else if(!memcmp(type,"PLTE",4)) {
            assert(n==768 && data[3]==0 && data[4]==182 && data[5]==255);
            gotPalette=true;
        } else if(!memcmp(type,"tRNS",4)) {
            assert(n==256 && data[0]==0 && data[128]==128 && data[255]==255);
            gotTransparency=true;
        }
        offset+=n+12;
    }
    assert(offset==size && gotPalette && gotTransparency && gotIDAT);
}
int main() {
    BoostPeak peak;
    for(int sign=-1;sign<=1;sign+=2) {
        const double near=sign*.06;
        peak.setMetric(false);
        peak.reset(true,near);
        assert(peak.value==near);               // +/-0.1 PSI
        peak.setMetric(true);
        assert(!peak.value);                    // +/-0.00 bar; no peak or marker
        peak.observe(near);
        assert(!peak.value);
        peak.observe(12.5);
        peak.reset(true,near);
        assert(!peak.value);
        peak.observe(sign*.073);
        assert(peak.value==sign*.073);          // +/-0.01 bar
        peak.setMetric(false);
        assert(peak.value==sign*.073);
        peak.reset(false,0);
    }
    const double zeros[]={0.0,-0.0,-0.049999,0.049999};
    for(unsigned i=0;i<sizeof zeros/sizeof zeros[0];++i) {
        peak.observe(14.3);
        assert(peak.value==14.3);
        peak.reset(true,zeros[i]);
        assert(!peak.value);
        peak.observe(zeros[i]);
        assert(!peak.value);
        assert(!std::signbit(peak.displayPsi(zeros[i])));
        peak.observe(0.05);
        peak.observe(-0.2);
        assert(peak.value==0.05);
    }
    peak.reset(true,-0.05);
    assert(peak.value==-0.05);
    peak.reset(false,14.3);
    assert(!peak.value);
    // Missing data clears the entire overlay, with no residual ink.
    assert(arc.render(-1));
    assert(!memcmp(arc.raw,prior,sizeof prior));
    check_png();
    for(int degree=0;degree<=270;++degree) {
        assert(arc.render(degree));
        assert(!arc.render(degree));
        assert(memcmp(arc.raw,prior,sizeof prior));
        memcpy(prior,arc.raw,sizeof prior);
        if(degree==90) {
            for(unsigned i=0;i<sizeof prior;++i) assert(!arc.raw[i]);
            continue;
        }
        assert(painted(26,degree<90?169:167));
        assert(!painted(26,degree<90?166:170));
        assert(!painted(179,168) && !painted(179,333));
        bool partial=false;
        for(unsigned i=0;i<sizeof prior;++i) if(arc.raw[i] && arc.raw[i]<255) partial=true;
        assert(partial);
        // Interior samples must fill continuously from zero toward boost or vacuum.
        for(int sample=0;sample<=270;sample+=5) {
            const double a=(sample+90)*3.141592653589793/180;
            int sx=int(179+153*std::cos(a)+0.5), sy=int(168+153*std::sin(a)+0.5);
            const int start=degree<90?degree:90, end=degree>90?degree:90;
            if(sample>start && sample<end) assert(painted(sx,sy));
            if(sample<start-1 || sample>end+1) assert(!painted(sx,sy));
        }
        if(degree%45==0) check_png();
    }
    assert(arc.render(90));
    assert(!painted(179,15) && !painted(33,152) && !painted(26,168));
    assert(arc.render(-1));
    for(unsigned i=0;i<sizeof prior;++i) assert(arc.raw[i]==0);
    check_png();
    // Switching views must regenerate even when the pressure is unchanged.
    assert(arc.render(-1,true));
    assert(arc.width==391 && arc.height==363);
    for(int degree=0;degree<=270;++degree) {
        assert(arc.render(degree,true));
        assert(!arc.render(degree,true));
        if(degree==90) {
            for(unsigned i=0;i<sizeof arc.raw;++i) assert(!arc.raw[i]);
        }
        for(int sample=0;sample<=270;++sample) {
            const double a=(sample+90)*3.141592653589793/180;
            const int x=int((179+153*std::cos(a))*391/358);
            const int y=int((168+153*std::sin(a))*363/337);
            if(sample==90 || sample==degree) continue;
            const bool inside=(sample>90 && sample<degree) || (sample<90 && sample>degree);
            assert(arc.raw[y*392+1+x]==(inside?255:0));
        }
    }
    assert(arc.render(270,false));
    check_png();
}
