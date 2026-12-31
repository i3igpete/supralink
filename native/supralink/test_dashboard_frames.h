// Synthetic inputs to the actual Home masks, topic painter and Screen compositor.
// Include from test_fullscreen.cpp, which supplies the in-memory Screen window.
#include "topic_screen.h"

static void renderFrames(bool metric,bool stress,bool save) {
    panelWidth=1280;
    panelHeight=480;
    expanded::View view;
    assert(view.open() && view.nativePanel());
    static readout::Renderer home;
    static boost_arc::Renderer arc;
    view.image(77,metric?5101:5100);
    view.image(76,stress?51613:51614);
    view.image(71,53000);
    view.image(72,53300);
    auto value=[&](int row,const char* text,int band=5) {
        // Hold the outside temperature in the warning fixture so both
        // fonts exercise the shorter field above its STALE tag.
        assert(home.rasterize(row,text,band,stress && row==4,true));
        view.indexed(110+row,home.width,home.height,home.pixels,0,readout::colors[band],true);
    };
    auto pressure=[&](int row,double psi,int band=5) {
        char text[32];
        snprintf(text,sizeof text,metric?"%.2f":"%.1f",metric?psi/14.5038:psi);
        value(row,text,band);
    };
    auto temperature=[&](int row,double c,int band) {
        char text[32];
        snprintf(text,sizeof text,metric?"%.0f^C":"%.0f^F",metric?c:c*1.8+32);
        value(row,text,band);
    };
    const double boost=stress?1.91*14.5038:18.6, peak=stress?29.0076:23.2;
    pressure(0,boost);
    pressure(1,peak,3);
    arc.renderPsi(true,boost,true);
    view.indexed(70,arc.width,arc.height,arc.raw,0,boost_arc::BLUE,true);
    view.image(78,51801+int(30.5+30*peak/14.5038));
    value(2,stress?"11.2":"14.7");
    pressure(17,stress?12:79.8,stress?4:5);
    temperature(3,stress?64:30,stress?3:5);
    temperature(4,stress?-28:19,stress?1:5);
    value(16,"--",4);
    value(18,"--",1);
    const double fluids[]={stress?138.:96.,stress?122.:89.,stress?118.:79.5};
    for(int i=0;i<3;++i) {
        temperature(5+i,fluids[i],i==2?(stress?2:1):(stress?4:2));
        view.image(73+i,51450+(stress?39-i*3:18-i*4));
    }
    const double tires[]={35.5,33.4,34.1,34.8}, hot[]={2.9,2.6,2.1,0};
    const int bands[]={4,2,1,0}, temps[]={72,58,29,0};
    for(int i=0;i<4;++i) {
        int band=stress?bands[i]:1;
        view.image(79+i,51900+band);
        if(!band) {
            value(8+2*i,metric?"-- bar":"-- PSI",0);
            value(9+2*i,metric?"--^C":"--^F",0);
        } else {
            double psi=stress?hot[i]*14.5038:tires[i];
            char text[32];
            snprintf(text,sizeof text,metric?"%.2f bar":"%.1f PSI",metric?psi/14.5038:psi);
            value(8+2*i,text);
            temperature(9+2*i,stress?temps[i]:28-i,band);
        }
    }

    static topics::DashboardScreen display;
    drive::Watch watch;
    snapshot s={};
    put(&s,PRESSURE,stress?46.1:70); put(&s,RPM,stress?6975:5977);
    put(&s,OIL,stress?137:105); put(&s,COOLANT,stress?128:94);
    put(&s,RADIATOR,stress?109:85.6); put(&s,RADIATOR_FAN_REQUEST,stress?100:24);
    put(&s,TURBO_PUMP_ACTUAL,stress?255:0); put(&s,TURBO_PUMP_TARGET,stress?255:0);
    put(&s,INTAKE,stress?88:30); put(&s,OUTSIDE,stress?-28:22.22);
    put(&s,MANIFOLD,stress?-14.2:0); put(&s,PRE_THROTTLE,stress?104:43.33);
    put(&s,FUEL_TEMP,stress?82:47.78); put(&s,FUEL_FLOW,stress?200:78.4);
    put(&s,RAIL_ACTUAL,stress?4300:1450); put(&s,RAIL_TARGET,stress?4500:1600);
    put(&s,AFR,stress?10:14.7);
    const double angles[]={10.2,3.6,10.1,10,10.3,9.8}, extreme[]={6.2,-2,2,5.8,9.6,12.8};
    const double median=stress?6:10;
    put(&s,IGN_OUTPUT,median); put(&s,IGN_ACTUAL,stress?5.5:10.5); put(&s,IGN_TARGET,12);
    s.ignition.median=median; s.ignition.comparable=63;
    for(unsigned i=0;i<6;++i) {
        double angle=stress?extreme[i]:angles[i];
        put(&s,CYL1+i,angle);
        s.ignition.deviation[i]=angle-median;
    }
    s.updated=s.valid;
    s.ignition_load=IGN_LOAD_PAIRED;
    // Supply a settled running engine before comparing drive minima. A
    // cold-start snapshot alone intentionally has no oil pressure peak.
    const unsigned now=2000+drive::START_GRACE_MS+120;
    for(unsigned t=2000;t<now;t+=1000) {
        s.time=s.ignition.time=t;
        watch.observe(s);
    }
    s.time=s.ignition.time=now;
    watch.observe(s);
    assert(watch.has(drive::MARGIN_MIN));
    display.watch=&watch;
    display.bar=metric;
    // Held oil temperature also marks the calculated minimum as stale.
    display.staleChannels=stress?(BIT(PRESSURE)|BIT(OIL)):0;
    display.tankLitres=topics::Reading(stress?.9:31.8,true);
    display.boostPeakPsi=stress?29.0076:16.8;
    display.railDifference=topics::Reading(stress?-200:-150,true);
    gm::View meter={};
    meter.lateral.set(stress?1.20:.42); meter.longitudinal.set(stress?-.9:-.31);
    meter.rpm.set(stress?6995:3960); meter.pressure.set(stress?12:52.4);
    meter.lastSide=-1; meter.lastRpm.set(stress?6850:4850); meter.lastPressure.set(stress?16.68:38.6);
    meter.held[gm::Left].set(.82); meter.held[gm::Right].set(.79);
    meter.held[gm::Brake].set(.71); meter.held[gm::Accel].set(.36);
    meter.extreme[gm::Left].set(stress?1.26:.95); meter.extreme[gm::Right].set(stress?1.36:.88);
    meter.extreme[gm::Brake].set(stress?1.31:1.05); meter.extreme[gm::Accel].set(stress?.70:.45);
    meter.combined.set(stress?1.50:1.08);
    for(unsigned k=0;k<gm::Sectors;++k)
        meter.reach[k]=k>=50 && k<=58?1.05f:k>=33 && k<=39?.95f:k<=3 || k>=69?.88f:.6f;

    for(int page=0;page<=G_METER_PAGE;++page) {
        display.select(page,now);
        display.setPanel(true);
        if(stress) display.warningMarkers(watch,now);
        else memset(display.markers,0,sizeof display.markers);
        assert(display.render(s,!metric,now,&meter));
        assert(!display.render(s,!metric,now+1,&meter));
        assert(display.width==(page?1280:1172));
        view.topic(display.width,display.height,display.raw,topics::palette);
        view.image(151,display.footerImage());
        view.present(now+page);
        assert(view.visible());
        if(save) {
            char path[80];
            snprintf(path,sizeof path,"%s-%s-%s-%d.bgra",readout::boldEnabled()?"gt7":"standard",metric?"metric":"imperial",stress?"stress":"normal",page+1);
            FILE* file=fopen(path,"wb");
            assert(file);
            for(unsigned y=0;y<panelHeight;++y) assert(fwrite(frame[y],4,panelWidth,file)==panelWidth);
            assert(!fclose(file));
        }
    }
    display.watch=0;
    display.setPanel(false);
    assert(display.draw(s,!metric,now+80,&meter));
    view.close();
}
