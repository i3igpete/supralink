#include <cassert>
#include <cstdio>
#include <cstring>
#include "readout.h"
#include "dashboard_preferences.h"

// The last lit column belongs to the unit, even when the number changes width.
static int unitEdge(readout::Renderer& r,unsigned row,const char* text,bool stale,bool panel) {
    assert(r.rasterize(row,text,5,stale,panel));
    for(int x=r.width-1;x>=0;--x)
        for(int y=0;y<r.height-(stale?(panel?17:16):0);++y)
            if(r.pixels[y*(r.width+1)+1+x]>=96) return x;
    assert(false);
    return -1;
}
static void check_fixed_units() {
    readout::Renderer r;
    for(int bold=0;bold<2;++bold) for(int panel=0;panel<2;++panel) {
        readout::setBold(bold!=0);
        for(int row=3;row<=18;++row) {
            if(row==17) continue; // Oil pressure uses a separate caption.
            const bool pedal=row==16 || row==18;
            const bool tire=row>=8 && row<16 && !(row%2);
            for(int stale=0;stale<=(pedal?0:1);++stale) for(int metric=0;metric<2;++metric) {
                const char* low=pedal?"0%":tire?(metric?"0.01 bar":"1.0 PSI"):(metric?"9^C":"9^F");
                const char* high=pedal?"99.9%":tire?(metric?"6.89 bar":"99.9 PSI"):(metric?"-35^C":"213^F");
                const int edge=unitEdge(r,row,low,false,panel);
                assert(unitEdge(r,row,low,stale,panel)==edge);
                // Moving the baseline up must only trim empty mask rows.
                for(int x=0;x<r.width;++x) assert(r.pixels[1+x]<96);
                assert(unitEdge(r,row,high,stale,panel)==edge);
                if(!pedal) {
                    const char* missing=tire?(metric?"-- bar":"-- PSI"):(metric?"--^C":"--^F");
                    assert(unitEdge(r,row,missing,stale,panel)==edge);
                }
            }
        }
    }
    readout::setBold(false);
}
int main() {
    check_fixed_units();
    readout::Renderer r;
    char rounded[]="-0.00", genuine[]="-0.01";
    assert(!strcmp(readout::unsignedZero(rounded),"0.00"));
    assert(!strcmp(readout::unsignedZero(genuine),"-0.01"));
    // Standard is the startup font. Its round 8s have much less ink near
    // the top than the flat-topped custom numerals.
    assert(r.rasterize(0,"88.8",5));
    int standardTop=0;
    for(int x=0;x<266;++x) standardTop+=r.pixels[18*267+1+x]>128;
    assert(standardTop<75);
    assert(!readout::boldEnabled());
    unsigned char saved[sizeof r.pixels];
    for(int panel=0;panel<=1;++panel) {
        for(int row=0;row<19;++row) {
            const char* value=row==16 || row==18?"100%":row==8?"2.15 bar":row==9?"118^F":"19.9";
            for(int held=0;held<=(row==16 || row==18?0:1);++held) {
                readout::setBold(false);
                unsigned n=r.rasterize(row,value,5,held,panel);
                assert(n);
                memcpy(saved,r.pixels,n);
                readout::setBold(true);
                assert(r.rasterize(row,value,5,held,panel)==n);
                assert(memcmp(saved,r.pixels,n));
                readout::setBold(false);
                assert(r.rasterize(row,value,5,held,panel)==n && !memcmp(saved,r.pixels,n));
            }
        }
    }
    assert(r.draw(19,"WARMED UP bar",5));
    assert(r.draw(0,"-1.00",5,true));
    assert(r.draw(16,"99.9%",5));
    readout::setBold(true);
    // A negative boost reading must stay inside the scale labels.
    assert(r.rasterize(0,"-14.5",5));
    for(int y=0;y<73;++y) for(int x=0;x<266;++x)
        if(x<61 || x>204) assert(!r.pixels[y*267+1+x]);
    assert(r.rasterize(0,"88.8",5));
    // The broad, flat top of each 8 spans most of its cell.
    int top=0;
    for(int x=0;x<266;++x) top+=r.pixels[18*267+1+x]>128;
    assert(top>=75);
    const char* boost[]={"--","0.0","0.00","-1.00","-14.5","29.0","2.00"};
    for(unsigned i=0;i<sizeof boost/sizeof *boost;++i) {
        for(int held=0;held<=1;++held) {
            assert(r.rasterize(0,boost[i],5,held,true));
            assert(r.width==291 && r.height==79);
            unsigned ink=0, tag=0;
            for(int y=0;y<r.height;++y) for(int x=0;x<r.width;++x) {
                if(!r.pixels[y*(r.width+1)+x+1]) continue;
                assert(x>=69 && x<222);
                if(y>=65) ++tag;
                else ++ink;
            }
            assert(ink>100 && (held?tag>100:tag==0));
        }
    }
    DashboardPreferences prefs;
    prefs.bits|=DashboardPreferences::Fullscreen;
    prefs.setMetric(true);
    assert(prefs.fullscreen() && prefs.metric() && (prefs.bits & 0x7fe)==0x7fe);
    prefs.setMetric(false);
    assert(prefs.fullscreen() && !prefs.metric() && !(prefs.bits & 0x7fe));
    for(unsigned i=0;i<16;++i) {
        assert(r.draw(i,"19.9",4,true));
        const readout::Row& row=readout::rows[i];
        unsigned ink=0;
        for(unsigned y=row.height-14;y<row.height;++y)
            for(unsigned x=0;x<row.width;++x) ink+=r.pixels[y*(row.width+1)+1+x]!=0;
        assert(ink>=100);
    }
    // The PSI context has its own caption, including an empty Off state.
    assert(sizeof readout::rows / sizeof readout::rows[0] == 20);
    const char* contexts[]={"","COLD PSI","WARMED UP PSI"};
    for(unsigned wheel=0;wheel<4;++wheel) {
        assert(r.draw(8+2*wheel,"2.15 bar",2));
        assert(r.draw(8+2*wheel,"6.89 bar",4,true));
    }
    for (unsigned i=0;i<sizeof contexts/sizeof contexts[0];++i)
        assert(r.draw(19,contexts[i],5));
    // Full-width samples check field alignment. Shorter values keep the same suffix edge above.
    const char* samples[]={"14.2","14.2","--","148^F","172^F","221^F","208^F","189^F",
        "35.0 PSI","113^F","35.3 PSI","140^F","35.6 PSI","122^F","35.9 PSI","158^F","99.9%","950.5","88.8%"};
    for(unsigned i=0;i<sizeof samples/sizeof samples[0];++i) {
        const readout::Row& row=readout::rows[i];
        for(unsigned band=0;band<6;++band) {
            assert(r.draw(i,samples[i],band)>0);
            // The first PLTE entry must match the color used by the fullscreen renderer.
            unsigned rgb=(unsigned(r.png[41])<<16)|(unsigned(r.png[42])<<8)|r.png[43];
            assert(rgb==readout::colors[band]);
            unsigned left=row.width,right=0;
            for(unsigned y=0;y<row.height;++y) {
                for(unsigned x=0;x<row.width;++x) {
                    if(r.pixels[y*(row.width+1)+x+1]<96) continue;
                    if(x<left) left=x;
                    if(x>right) right=x;
                }
            }
            assert(left<=right);
            int offset=(int)(left+right)-(int)(row.width-1);
            if(row.align==1) assert(offset>=-9 && offset<=9);
            else if(row.align==2) assert(right+6>=row.width);
            else assert(left<=6);
        }
    }
    assert(r.draw(0,"-14.7",5) && r.draw(5,"392^F",4));
    assert(r.draw(10,"-- PSI",0) && r.draw(11,"--^C",0));
    assert(r.draw(16,"",5) && r.draw(16,"--",5) && r.draw(16,"100.0%",4) && r.draw(18,"0%",1));
    assert(!r.draw(0,"?",0) && !r.draw(0,"0",6));
    std::puts("PASS: native PNG generation, value alignment, temperature bands and unavailable glyphs");
}
