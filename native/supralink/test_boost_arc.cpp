#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <limits>
#include <zlib.h>
#include "boost_arc.h"
#include "boost_peak.h"
#include "reading_hold.h"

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
// Replay the previous whole-degree mapping against the same flat tip.
static bool wholeDegree(double psi,bool panel) {
    return arc.render(int((psi+14.5038)*270/43.5114+0.5),panel);
}

static unsigned long frames[871];
// Check the tip independently of the fixed-point angle and lookup table.
// At the pixel nearest its centre, alpha follows distance to the flat edge.
static void checkTip(double psi) {
    const double angle=std::fabs(psi)*3.141592653589793/(2*14.5038);
    const double dx=-std::cos(angle), dy=std::sin(angle);
    const int sign=psi<0?1:-1;
    const int col=int((179+153*dx)*arc.width/358);
    const int row=int((168+sign*153*dy)*arc.height/337);
    const double x=(col+0.5)*358/arc.width-179;
    const double v=sign*((row+0.5)*337/arc.height-168);
    const double d=v*dx-x*dy;
    const double coverage=0.5+(d<v?d:v);
    const int expected=coverage<=0?0:coverage>=1?255:int(255*coverage);
    const int actual=arc.raw[row*(arc.width+1)+1+col];
    // Allow 0.06 px for rounding coordinates, the normal and coverage.
    assert(std::fabs(double(actual-expected))<16);
}

static int sweep(bool panel,int direction,bool legacy) {
    static unsigned char last[sizeof arc.raw];
    const int start=direction>0?-290:580;
    int changedFrames=0, largestDelta=0;
    for(int tick=start;tick>=-290 && tick<=580;tick+=direction) {
        const double psi=tick/20.0;
        const bool changed=legacy?wholeDegree(psi,panel):arc.renderPsi(true,psi,panel);
        const int count=(arc.width+1)*arc.height;
        if(!legacy) {
            assert(!arc.renderPsi(true,psi,panel));
            if(tick) checkTip(psi);
            const unsigned long checksum=crc32(0,arc.raw,count);
            if(direction>0) frames[tick+290]=checksum;
            else assert(frames[tick+290]==checksum);
        }
        if(tick!=start) {
            if(!legacy) assert(changed);
            if(!changed) continue;
            ++changedFrames;
            const bool growing=direction*tick>0;
            int delta=0;
            for(int i=0;i<count;++i) {
                const int difference=arc.raw[i]-last[i];
                assert(growing ? difference>=0 : difference<=0);
                delta+=growing?difference:-difference;
            }
            assert(delta>0);
            if(delta>largestDelta) largestDelta=delta;
        }
        memcpy(last,arc.raw,count);
    }
    assert(changedFrames==(legacy?270:870));
    return largestDelta;
}

static void checkSweep(bool panel) {
    const int oldJump=sweep(panel,1,true);
    const int newJump=sweep(panel,1,false);
    assert(oldJump==sweep(panel,-1,true));
    assert(newJump==sweep(panel,-1,false));
    // Sum of changed alpha divided by 255 gives equivalent opaque pixels.
    assert(newJump*2<oldJump);
    std::printf("%s largest change %.2f -> %.2f opaque pixels per 0.05 PSI\n",
                panel?"Panel":"RHMI",oldJump/255.0,newJump/255.0);

    // The first frame after each abrupt change must match the slow sweep.
    const int jumps[]={0,557,-258,580,-290,1,-1,0};
    for(unsigned i=0;i<sizeof jumps/sizeof jumps[0];++i) {
        assert(arc.renderPsi(true,jumps[i]/20.0,panel));
        assert(crc32(0,arc.raw,(arc.width+1)*arc.height)==frames[jumps[i]+290]);
    }
}

static void checkPressure(bool panel) {
    arc.renderPsi(true,0,panel);
    const int count=(arc.width+1)*arc.height;
    for(int i=0;i<count;++i) assert(!arc.raw[i]);
    assert(!arc.renderPsi(true,0.0249,panel));
    assert(arc.renderPsi(true,0.025,panel));
    assert(!arc.renderPsi(true,0.0749,panel));
    assert(arc.renderPsi(true,-0.025,panel));
    assert(!arc.renderPsi(true,-0.0749,panel));
    assert(arc.renderPsi(true,-0.0249,panel));
    assert(arc.renderPsi(true,-14.5038,panel));
    assert(!arc.render(0,panel) && !arc.renderPsi(true,-100,panel));
    assert(crc32(0,arc.raw,count)!=frames[0]);
    assert(arc.renderPsi(true,29.0076,panel));
    assert(!arc.render(270,panel) && !arc.renderPsi(true,100,panel));
    assert(crc32(0,arc.raw,count)!=frames[870]);
    assert(arc.renderPsi(true,std::numeric_limits<double>::quiet_NaN(),panel));
    for(int i=0;i<count;++i) assert(!arc.raw[i]);
    assert(!arc.renderPsi(true,std::numeric_limits<double>::infinity(),panel));
    assert(!arc.renderPsi(false,9,panel));
    assert(arc.renderPsi(true,12.53,panel));
    assert(arc.renderPsi(true,12.53,!panel));
    assert(arc.renderPsi(true,12.53,panel));
    if(!panel) check_png();
}

static void checkHeldReading(bool panel) {
    ReadingHold hold;
    snapshot sample=snapshot();
    sample.time=1000;
    sample.updated=BIT(BOOST);
    put(&sample,BOOST,16.234);
    hold.observe(sample);
    BoostPeak peak;
    peak.observe(sample.value[BOOST]);
    assert(arc.renderPsi(sample.valid&BIT(BOOST),sample.value[BOOST],panel));
    for(int metric=1;metric>=0;--metric) {
        peak.setMetric(metric);
        assert(hold.display(sample,1251)==BIT(BOOST));
        assert(!arc.renderPsi(sample.valid&BIT(BOOST),sample.value[BOOST],panel));
        assert(sample.value[BOOST]==16.234 && peak.value==16.234);
    }
    assert(!hold.display(sample,3501) && !(sample.valid&BIT(BOOST)));
    assert(arc.renderPsi(sample.valid&BIT(BOOST),sample.value[BOOST],panel));
    for(int i=0;i<(arc.width+1)*arc.height;++i) assert(!arc.raw[i]);
    if(!panel) check_png();
}

static void timeSweep(bool panel) {
    const std::clock_t start=std::clock();
    for(int tick=-290;tick<=580;++tick) {
        assert(arc.renderPsi(true,tick/20.0,panel));
        if(!panel) assert(arc.encode());
    }
    std::printf("%s host CPU mean %.3f ms/frame\n",
                panel?"Panel raster":"RHMI raster + PNG",
                (std::clock()-start)*1000.0/CLOCKS_PER_SEC/871);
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
    for(int panel=0;panel<=1;++panel) {
        checkSweep(panel);
        checkPressure(panel);
        checkHeldReading(panel);
        timeSweep(panel);
    }
}
