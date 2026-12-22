#include <assert.h>
#include <stdio.h>
#include "dashboard.h"
#include "drive_watch.h"

static snapshot read(uint64_t t,unsigned ch,double value,unsigned page=0) {
    snapshot s=snapshot();
    s.time=t; s.page=page; s.updated=BIT(ch);
    put(&s,ch,value);
    return s;
}

static void checkTemperaturePeaks() {
    drive::Watch watch;
    const unsigned start=watch.revision();
    assert(!watch.has(drive::OIL_MAX));
    watch.observe(read(1000,OIL,104));
    watch.observe(read(2000,OIL,131));
    watch.observe(read(3000,OIL,99));
    assert(watch.has(drive::OIL_MAX) && watch.peak(drive::OIL_MAX)==131);
    assert(watch.revision()!=start);
    // A failed read or a value carried from an earlier read is no reading.
    snapshot stale=read(4000,RPM,900);
    put(&stale,OIL,150);
    watch.observe(stale);
    snapshot failed=read(5000,OIL,160);
    failed.valid=0;
    watch.observe(failed);
    assert(watch.peak(drive::OIL_MAX)==131);
    watch.observe(read(6000,RADIATOR,95,2));
    watch.observe(read(6000,INTAKE,41,3));
    assert(watch.peak(drive::RADIATOR_MAX)==95 && watch.peak(drive::INTAKE_MAX)==41);
    watch.reset();
    assert(!watch.has(drive::OIL_MAX) && !watch.has(drive::INTAKE_MAX));
}

static void checkMargin() {
    drive::Watch watch;
    watch.observe(read(1000,OIL,100));
    // At rest the pressure is zero and the model does not apply.
    watch.observe(read(1100,RPM,0));
    watch.observe(read(1150,PRESSURE,0));
    assert(!watch.has(drive::MARGIN_MIN));
    assert(watch.band(OIL_PAGE,1200)==0);
    // The engine starts at 2000. Its first ten seconds give no margin.
    watch.observe(read(2000,RPM,3000));
    watch.observe(read(2100,PRESSURE,20));
    assert(!watch.has(drive::MARGIN_MIN));
    // A pressure read with engine speed from the same moment gives one margin.
    const uint64_t t=12000;
    watch.observe(read(t,OIL,100));
    watch.observe(read(t,PRESSURE,60));
    watch.observe(read(t+100,RPM,3000));
    const double floor=limits::oilPressureFloor(3000,100);
    assert(watch.has(drive::MARGIN_MIN) && watch.peak(drive::MARGIN_MIN)==60-floor);
    assert(watch.band(OIL_PAGE,t+100)==0);
    watch.observe(read(t+1000,RPM,3000));
    watch.observe(read(t+1100,PRESSURE,floor+2));
    assert(watch.peak(drive::MARGIN_MIN)==2 && watch.lowestMarginPressure()==floor+2);
    // Amber marks the tab only once it lasted a second.
    assert(watch.band(OIL_PAGE,t+1100)==0);
    watch.observe(read(t+2000,RPM,3000));
    watch.observe(read(t+2100,PRESSURE,floor+2));
    assert(watch.band(OIL_PAGE,t+2100)==3);
    // Pressure and engine speed too far apart are no pair.
    watch.observe(read(t+3000,PRESSURE,floor-6));
    assert(watch.peak(drive::MARGIN_MIN)==2);
    watch.observe(read(t+3300,RPM,3000));
    assert(watch.peak(drive::MARGIN_MIN)==-6 && watch.lowestMarginPressure()==floor-6);
    // Still low since t+1100: red at once, the hold has passed.
    assert(watch.band(OIL_PAGE,t+3300)==4);
    // One good reading ends the event; the next low one waits again.
    watch.observe(read(t+3400,PRESSURE,60));
    assert(watch.band(OIL_PAGE,t+3400)==0);
    watch.observe(read(t+3500,PRESSURE,floor-6));
    assert(watch.band(OIL_PAGE,t+3500)==0);
    watch.observe(read(t+4400,RPM,3000));
    watch.observe(read(t+4500,PRESSURE,floor-6));
    assert(watch.band(OIL_PAGE,t+4500)==4);
    // A fresh high pressure cannot inherit a low margin from an older pair.
    watch.observe(read(t+5100,PRESSURE,60));
    assert(watch.band(OIL_PAGE,t+5100)==0);
}

static void checkShutdownPressure() {
    for(unsigned stopped=0;stopped<2;++stopped) {
        drive::Watch w;
        w.observe(read(1000,RPM,1200));
        w.observe(read(11000,OIL,20));
        w.observe(read(11000,RPM,1200));
        w.observe(read(11010,PRESSURE,36));
        // The pressure channel can reach zero one poll before RPM does.
        w.observe(read(11100,PRESSURE,0));
        w.observe(read(11120,RPM,stopped?0:1200));
        if(stopped) {
            w.observe(read(13000,RPM,1200));
            w.observe(read(13010,PRESSURE,36));
            assert(w.lowestMarginPressure()==36 && !w.redAlert(13010));
        } else {
            assert(w.lowestMarginPressure()==0);
            w.observe(read(12100,PRESSURE,0));
            assert(w.redAlert(12100));
        }
    }
}

static void checkPressureContinuity() {
    drive::Watch gap;
    gap.observe(read(1000,RPM,1200));
    gap.observe(read(2900,PRESSURE,15));
    gap.observe(read(4100,RPM,1200));
    gap.observe(read(4110,PRESSURE,15));
    assert(!gap.redAlert(4110));
    gap.observe(read(5110,PRESSURE,15));
    assert(gap.redAlert(5110));

    drive::Watch start;
    start.observe(read(100,RPM,0));
    start.observe(read(200,PRESSURE,0));
    start.observe(read(1400,RPM,1200));
    start.observe(read(1410,PRESSURE,15));
    assert(!start.redAlert(1410)); // Pre-start zero is not a running sample.
    start.observe(read(2410,PRESSURE,15));
    assert(start.redAlert(2410));

    drive::Watch w;
    w.observe(read(1000,RPM,1200));
    w.observe(read(1010,PRESSURE,15));
    w.observe(read(2010,RPM,1200));
    w.observe(read(2020,COOLANT,80));
    assert(!w.redAlert(2020)); // Only one pressure sample.
    w.observe(read(2030,PRESSURE,15));
    assert(w.redAlert(2030));
    w.seen(OIL_PAGE,2030);
    w.observe(read(6000,RPM,1200));
    w.observe(read(6010,PRESSURE,15));
    assert(!w.redAlert(6010)); // No confirmation across an expired sample.
    w.observe(read(6500,RPM,0));
    w.observe(read(7500,RPM,1200));
    w.observe(read(7510,PRESSURE,15));
    assert(!w.redAlert(7510));
    w.observe(read(8509,PRESSURE,15));
    assert(!w.redAlert(8509));
    w.observe(read(8510,PRESSURE,15));
    assert(w.redAlert(8510));
}

static void checkPeakResetWhileRunning() {
    drive::Watch w;
    w.observe(read(1000,RPM,3000));
    w.observe(read(11000,RPM,3000));
    w.reset();
    w.observe(read(11100,OIL,90));
    w.observe(read(11100,RPM,3000));
    w.observe(read(11100,PRESSURE,30));
    assert(w.has(drive::MARGIN_MIN) && w.peak(drive::MARGIN_MIN)==-9);
    w.observe(read(12100,RPM,3000));
    w.observe(read(12100,PRESSURE,30));
    assert(w.redAlert(12100));
    w.observe(read(12200,RPM,0));
    w.reset();
    w.observe(read(13000,RPM,3000));
    w.observe(read(13000,OIL,90));
    w.observe(read(13000,PRESSURE,30));
    assert(!w.has(drive::MARGIN_MIN));
}

static void checkPressureBreaks() {
    for(unsigned fault=0;fault<3;++fault) {
        drive::Watch w;
        w.observe(read(1000,RPM,1100));
        w.observe(read(1020,PRESSURE,15));
        snapshot interrupted=read(1600,fault==0?PRESSURE:RPM,1100);
        if(fault==2) interrupted.link_generation=1;
        else interrupted.valid=0;
        w.observe(interrupted);
        snapshot pair=read(2050,PRESSURE,15);
        pair.link_generation=interrupted.link_generation;
        pair.updated|=BIT(RPM);
        put(&pair,RPM,1100);
        w.observe(pair);
        assert(!w.redAlert(2050));
        pair.time=3050;
        w.observe(pair);
        assert(w.redAlert(3050));
    }
    // RPM just after the start window cannot pull an earlier pressure into peaks.
    drive::Watch w;
    w.observe(read(1000,RPM,3000));
    w.observe(read(10900,OIL,90));
    w.observe(read(10999,PRESSURE,30));
    w.observe(read(11000,RPM,3000));
    assert(!w.has(drive::MARGIN_MIN));
    w.observe(read(11001,PRESSURE,30));
    assert(w.has(drive::MARGIN_MIN));
}

// A cold start: the engine flares to 2000 RPM while the pressure builds.
static void checkStart() {
    drive::Watch watch;
    bool blink=false;
    watch.observe(read(1000,OIL,20));
    watch.observe(read(1000,RPM,0));
    // 2.45 bar at 2000 RPM is below the calculated minimum, but within the
    // first ten seconds only the fixed 1.5 bar floor counts.
    for(uint64_t t=2000;t<=6000;t+=100) {
        watch.observe(read(t,RPM,t<4000?2000:1100));
        watch.observe(read(t+20,PRESSURE,2.45*14.5038));
        assert(watch.band(OIL_PAGE,t+20)==0);
    }
    assert(watch.marker(OIL_PAGE,6020,blink)==0 && !watch.redAlert(6020));
    // A short dip below 1.5 bar while the pressure builds does not mark the tab.
    watch.observe(read(6100,PRESSURE,15));
    watch.observe(read(6500,PRESSURE,15));
    watch.observe(read(6600,PRESSURE,2.45*14.5038));
    assert(watch.marker(OIL_PAGE,6600,blink)==0 && !watch.redAlert(6600));
    // A dip that lasts a second does, also during the start.
    for(uint64_t t=7000;t<=8100;t+=100) watch.observe(read(t,PRESSURE,15));
    assert(watch.band(OIL_PAGE,8100)==4 && watch.redAlert(8100));
    // Cold idle at the B58's normal 2.5 bar stays clear after the start.
    drive::Watch idle;
    idle.observe(read(1000,OIL,20));
    for(uint64_t t=2000;t<=20000;t+=100) {
        idle.observe(read(t,RPM,1200));
        idle.observe(read(t+20,PRESSURE,2.5*14.5038));
    }
    assert(idle.has(drive::MARGIN_MIN) && idle.marker(OIL_PAGE,20020,blink)==0);
}

static void checkMarkers() {
    drive::Watch watch;
    bool blink=true;
    // Hot coolant marks Oil & Cooling.
    assert(watch.marker(OIL_PAGE,1000,blink)==0 && !blink);
    watch.observe(read(1000,COOLANT,121,1));
    assert(watch.band(OIL_PAGE,1000)==4 && watch.redAlert(1000));
    assert(watch.marker(OIL_PAGE,1000,blink)==4 && blink);
    // Back in range: a red marker keeps blinking, and Overview keeps its red
    // strip, until the tab is opened.
    watch.observe(read(3000,COOLANT,98,1));
    assert(watch.band(OIL_PAGE,3000)==0 && watch.redAlert(3000));
    assert(watch.marker(OIL_PAGE,3000,blink)==4 && blink);
    assert(watch.marker(OIL_PAGE,3000+60000,blink)==4 && blink && watch.redAlert(3000+60000));
    watch.seen(OIL_PAGE,3000);
    assert(watch.marker(OIL_PAGE,3000,blink)==0 && !watch.redAlert(3000));
    // An old reading is no current warning, but it was latched.
    watch.observe(read(4000,INTAKE,60,1));
    assert(watch.band(INTAKE_PAGE,4000)==3);
    assert(watch.band(INTAKE_PAGE,4000+drive::expiry(INTAKE)+1)==0);
    // An amber marker stays steady and does not light the red strip.
    assert(watch.marker(INTAKE_PAGE,4000+drive::expiry(INTAKE)+1,blink)==3 && !blink);
    assert(!watch.redAlert(4000+drive::expiry(INTAKE)+1));
    // Cold fluids are no warning; gearbox heat marks Home.
    watch.observe(read(5000,OIL,30,2));
    assert(watch.band(OIL_PAGE,5000)==0);
    watch.observe(read(5000,TRANS,125,2));
    assert(watch.band(OVERVIEW_PAGE,5000)==4);
    // Tabs without limits have no marker.
    assert(watch.marker(G_METER_PAGE,5000,blink)==0);
}

static void checkViewedRedRecovery() {
    drive::Watch watch;
    bool blink=false;
    watch.observe(read(1000,COOLANT,121));
    watch.seen(OIL_PAGE,1000);
    watch.observe(read(1100,BOOST,4));       // unrelated update after leaving Oil
    watch.observe(read(1200,COOLANT,122));   // the same ongoing fault
    assert(watch.redAlert(1200) && watch.marker(OIL_PAGE,1200,blink)==4 && blink);
    watch.observe(read(1300,COOLANT,98));
    assert(!watch.redAlert(1300) && watch.marker(OIL_PAGE,1300,blink)==0);

    watch.observe(read(1400,COOLANT,121));   // a new excursion after recovery
    watch.observe(read(1500,COOLANT,98));
    assert(watch.redAlert(1500));
    watch.seen(OIL_PAGE,1500);

    watch.observe(read(1600,COOLANT,121));
    watch.seen(OIL_PAGE,1600);
    watch.observe(read(1700,OIL,135));       // another fault on the same page
    watch.observe(read(1800,OIL,98));
    watch.observe(read(1900,COOLANT,98));
    assert(watch.redAlert(1900));
    watch.seen(OIL_PAGE,1900);
    assert(!watch.redAlert(1900));

    watch.observe(read(2000,COOLANT,121));
    watch.seen(OIL_PAGE,2000);
    const uint64_t later=2000+drive::expiry(COOLANT)+1;
    assert(!watch.redAlert(later));
    watch.observe(read(later,COOLANT,121)); // a new fault after the previous reading expired
    watch.observe(read(later+100,COOLANT,98));
    assert(watch.redAlert(later+100));
}

static snapshot sweep(uint64_t t,uint64_t comparable,const double deviation[6],unsigned page=1) {
    snapshot s=snapshot();
    s.time=t; s.page=page; s.updated=63ull<<CYL1;
    for(unsigned i=0;i<6;++i) put(&s,CYL1+i,10+deviation[i]);
    s.ignition.time=t; s.ignition.median=10; s.ignition.comparable=comparable;
    for(unsigned i=0;i<6;++i) s.ignition.deviation[i]=deviation[i];
    return s;
}

static void checkLoadFilter() {
    const double calm[6]={0,-1,0,0,0,0}, low[6]={0,-7,0,0,0,0};
    drive::Watch w;
    snapshot context={};
    context.page=IGNITION_PAGE;
    context.recent_tires=SNAPSHOT_DME_MOST;
    context.updated=7ull<<IGN_OUTPUT;
    // RPM is half a revolution/minute per count, filling is 0.75% per count.
    assert(!ignition_loaded(1600,17) && !ignition_loaded(5000,100));
    assert(!ignition_loaded(5999,100) && ignition_loaded(6000,80));
    assert(ignition_loaded(14000,80) && !ignition_loaded(14001,100));
    assert(!ignition_loaded(6000,79) && !ignition_loaded(10000,0));
    assert(!ignition_loaded(65535,80) && !ignition_loaded(10000,255));
    snapshot idle=sweep(900,63,low,IGNITION_PAGE);
    idle.ignition_load=IGN_LOAD_OFF;
    idle.recent_tires=SNAPSHOT_DME_MOST;
    w.observe(idle);
    assert(!w.hasRetard(1) && !w.redAlert(900));
    context.time=1000; context.ignition_load=IGN_LOAD_START;
    w.observe(context);
    assert(!w.tracking(1000));  // Wait for a completed interval.
    // A low-load candidate cannot confirm the first loaded outlier.
    snapshot live=sweep(1060,63,low,IGNITION_PAGE);
    live.recent_tires=SNAPSHOT_DME_MOST;
    w.observe(live);
    context.time=1150; w.observe(context);
    assert(!w.hasRetard(1) && !w.redAlert(1150));
    live=sweep(1210,63,calm,IGNITION_PAGE);
    live.recent_tires=SNAPSHOT_DME_MOST;
    w.observe(live);
    context.time=1260; w.observe(context);
    assert(w.retard(1)==-1 && w.tracking(1260));
    // Lift detected on the next summary discards the intervening readings.
    live=sweep(1320,63,low,IGNITION_PAGE);
    live.recent_tires=SNAPSHOT_DME_MOST;
    w.observe(live);
    context.time=1380; context.ignition_load=IGN_LOAD_OFF; w.observe(context);
    assert(!w.tracking(1380) && w.retard(1)==-1 && !w.redAlert(1380));
    context.time=1500; context.ignition_load=IGN_LOAD_START; w.observe(context);
    live.time=live.ignition.time=1560; w.observe(live);
    live.time=live.ignition.time=1620; w.observe(live);
    assert(!w.tracking(2201));
    context.time=2300; w.observe(context);
    assert(w.retard(1)==-1 && !w.redAlert(2300));
    live.time=live.ignition.time=2360; w.observe(live);
    live.time=live.ignition.time=2420; w.observe(live);
    context.time=2500; w.observe(context);
    assert(w.redAlert(2500) && w.retard(1)==-7);
    context.time=2600; context.ignition_load=IGN_LOAD_OFF; w.observe(context);
    assert(!w.tracking(2600) && w.retard(1)==-7 && w.band(IGNITION_PAGE,2600)==0);
    snapshot enet=sweep(2610,63,low,IGNITION_PAGE);
    enet.link_generation=1;
    w.observe(enet);
    // Switching transport clears the active band but preserves an unseen warning.
    assert(!w.band(IGNITION_PAGE,2610) && w.redAlert(2610) && w.retard(1)==-7);
    w.reset();
    assert(!w.tracking(2600) && !w.hasRetard(1));
    context.time=2700; context.ignition_load=IGN_LOAD_START; w.observe(context);
    live.time=live.ignition.time=2760; live.link_generation=1;
    w.observe(live);
    assert(!w.tracking(2760) && !w.hasRetard(1));
}

static void checkLoadContinuity() {
    const double low[6]={0,-7,0,0,0,0};
    const unsigned costs[]={60,120,150,151,200,250,300,301,400};
    for(unsigned j=0;j<sizeof costs/sizeof costs[0];++j) {
        drive::Watch w;
        const unsigned cost=costs[j];
        snapshot s={};
        s.recent_tires=SNAPSHOT_DME_MOST;
        s.page=IGNITION_PAGE;
        s.time=1000; s.ignition_load=IGN_LOAD_START;
        w.observe(s);
        for(unsigned i=0;i<3;++i) {
            for(unsigned k=1;k<=3;++k) {
                snapshot live=sweep(s.time+k*cost,63,low,IGNITION_PAGE);
                live.recent_tires=SNAPSHOT_DME_MOST;
                w.observe(live);
            }
            s.time+=4*cost;
            w.observe(s);
        }
        assert(w.tracking(s.time)==(cost<=300));
        assert(w.hasRetard(1)==(cost<=300));
        if(cost>300) continue;
        assert(w.redAlert(s.time));
        w.seen(IGNITION_PAGE,s.time);
        s.ignition_load=IGN_LOAD_NONE;
        s.page=OVERVIEW_PAGE; ++s.page_generation;
        s.time+=60; w.observe(s);
        assert(!w.tracking(s.time) && w.redAlert(s.time));
        assert(!w.redAlert(s.time+3000));
    }
    // A hidden lift may be discarded by the collector to process a queued
    // return. The first visible group must invalidate the pending red.
    drive::Watch w;
    snapshot c={};
    c.recent_tires=SNAPSHOT_DME_MOST;
    c.page=IGNITION_PAGE; c.time=120; c.ignition_load=IGN_LOAD_START;
    w.observe(c);
    snapshot a=sweep(180,63,low,IGNITION_PAGE);
    a.recent_tires=SNAPSHOT_DME_MOST;
    w.observe(a);
    a.time=a.ignition.time=240; w.observe(a);
    a.time=a.ignition.time=360; a.ignition_load=IGN_LOAD_RESET; w.observe(a);
    c.time=420; w.observe(c);
    assert(!w.redAlert(420) && !w.hasRetard(1));
}

static snapshot enetSweep(uint64_t t,uint64_t comparable,const double deviation[6],unsigned page=1) {
    snapshot s=snapshot();
    s.time=t; s.page=page; s.updated=63ull<<CYL1;
    s.ignition_load=IGN_LOAD_PAIRED;
    for(unsigned i=0;i<6;++i) put(&s,CYL1+i,10+deviation[i]);
    s.ignition.time=t; s.ignition.median=10; s.ignition.comparable=comparable;
    for(unsigned i=0;i<6;++i) s.ignition.deviation[i]=deviation[i];
    return s;
}

static void checkEnetFilter() {
    const double low[6]={0,-7,0,0,0,0};
    drive::Watch w;
    // RPM is half a revolution/minute per count, filling is 0.75% per count.
    assert(!ignition_loaded(1600,17) && !ignition_loaded(5000,100));
    assert(!ignition_loaded(5999,100) && ignition_loaded(6000,80));
    assert(ignition_loaded(14000,80) && !ignition_loaded(14001,100));
    assert(!ignition_loaded(6000,79) && !ignition_loaded(10000,0));
    assert(!ignition_loaded(65535,80) && !ignition_loaded(10000,255));

    snapshot s=enetSweep(1000,63,low);
    s.ignition_load=IGN_LOAD_OFF;
    w.observe(s);
    assert(!w.hasRetard(1) && !w.redAlert(1000));
    s.ignition_load=IGN_LOAD_PAIRED;
    s.time=s.ignition.time=1050;
    w.observe(s);
    assert(w.tracking(1050) && !w.hasRetard(1));
    s.time=s.ignition.time=1100;
    w.observe(s);
    assert(w.hasRetard(1) && w.retard(1)==-7 && w.redAlert(1100));
    drive::Watch crossing;
    crossing.observe(s);
    snapshot returned=s;
    returned.time=returned.ignition.time=1130;
    returned.ignition_load|=IGN_LOAD_RESET;
    crossing.observe(returned);
    assert(!crossing.hasRetard(1));
    returned.time=returned.ignition.time=1190;
    returned.ignition_load=IGN_LOAD_PAIRED;
    crossing.observe(returned);
    assert(crossing.hasRetard(1));
    w.seen(IGNITION_PAGE,1100);
    snapshot other=read(1110,COOLANT,90);
    ++other.page_generation;
    w.observe(other);
    assert(w.redAlert(1110) && !w.tracking(1110));
    assert(!w.redAlert(4110));
    s.time=s.ignition.time=1800;
    s.ignition_load=IGN_LOAD_NONE;
    s.ignition.deviation[1]=-9;
    w.observe(s);
    assert(!w.tracking(1800) && w.retard(1)==-7);
    s.time=s.ignition.time=1900;
    s.recent_tires=SNAPSHOT_DME_MOST;
    w.observe(s);
    assert(!w.tracking(1900) && w.retard(1)==-7);
}

static void checkIgnition() {
    drive::Watch watch;
    const double calm[6]={.2,-.4,.1,0,.3,-.2};
    watch.observe(enetSweep(1000,63,calm));
    assert(watch.hasRetard(1) && watch.retard(1)==-.4 && watch.band(IGNITION_PAGE,1000)==0);
    // An unconfirmed large deviation (not comparable) is never kept.
    const double knock[6]={.2,-6.4,.1,0,.3,-.2};
    watch.observe(enetSweep(2000,63&~2u,knock));
    assert(watch.retard(1)==-.4);
    watch.observe(enetSweep(2100,63,knock));
    assert(watch.retard(1)==-6.4 && watch.band(IGNITION_PAGE,2100)==4);
    // Each sweep counts once; later snapshots repeat its comparison.
    snapshot repeat=enetSweep(2100,63,knock);
    repeat.time=2150;
    watch.observe(repeat);
    assert(watch.band(IGNITION_PAGE,2150)==4);
    assert(watch.band(IGNITION_PAGE,2100+drive::ALERT_MS+1)==0);
    // The knock is over, but the warning stays until Ignition is opened.
    bool blink;
    assert(watch.marker(IGNITION_PAGE,2100+drive::ALERT_MS+1,blink)==4 && blink);
    assert(watch.redAlert(2100+drive::ALERT_MS+1));
    watch.seen(IGNITION_PAGE,2100+drive::ALERT_MS+1);
    assert(!watch.redAlert(2100+drive::ALERT_MS+1));
    // The most negative value stays for the drive.
    watch.observe(enetSweep(9000,63,calm));
    assert(watch.retard(1)==-6.4);
    // A different cylinder can start a new event even while the viewed one is still red.
    watch.observe(enetSweep(9100,63,knock));
    watch.seen(IGNITION_PAGE,9100);
    watch.observe(enetSweep(9200,63,knock));
    const double secondCylinder[6]={.2,-6.4,-6.1,0,.3,-.2};
    watch.observe(enetSweep(9300,63,secondCylinder));
    watch.observe(enetSweep(9400,63,calm));
    assert(watch.redAlert(9400));
    watch.seen(IGNITION_PAGE,9400);
    assert(!watch.redAlert(9400));
    // An old comparison carried in a later snapshot is not a new sweep.
    snapshot old=enetSweep(9500,63,knock);
    old.ignition.time=9000-IGNITION_MAX_AGE_MS-1;
    watch.reset();
    watch.observe(old);
    assert(!watch.hasRetard(1));
}

// The peaks that only mark their bars (Options > Peak markers).
static void checkBarPeaks() {
    drive::Watch watch;
    watch.observe(read(1000,RPM,3200,1));
    watch.observe(read(1100,RPM,6400,1));
    watch.observe(read(1200,RPM,900,1));
    watch.observe(read(1300,OUTSIDE,21,3));
    watch.observe(read(1400,OUTSIDE,18,3));
    watch.observe(read(1500,MANIFOLD,-9.5,3));
    watch.observe(read(1600,MANIFOLD,17.2,3));
    watch.observe(read(1700,MANIFOLD,3,3));
    assert(watch.peak(drive::RPM_MAX)==6400 && watch.peak(drive::OUTSIDE_MAX)==21);
    assert(watch.peak(drive::MANIFOLD_MAX)==17.2);
    watch.observe(read(2000,TURBO_PUMP_ACTUAL,0,OIL_PAGE));
    assert(watch.has(drive::PUMP_MAX) && watch.peak(drive::PUMP_MAX)==0);
    assert(!watch.has(drive::FAN_REQUEST_MAX));
    watch.observe(read(2100,RADIATOR_FAN_REQUEST,42.5,OIL_PAGE));
    watch.observe(read(2200,RADIATOR_FAN_REQUEST,24,OIL_PAGE));
    watch.observe(read(2300,TURBO_PUMP_ACTUAL,120,OIL_PAGE));
    assert(watch.peak(drive::FAN_REQUEST_MAX)==42.5);
    assert(watch.peak(drive::PUMP_MAX)==120);
    watch.reset();
    assert(!watch.has(drive::RPM_MAX) && !watch.has(drive::FAN_REQUEST_MAX) && !watch.has(drive::PUMP_MAX));
}

static void checkStatsIgnitionAlert() {
    drive::Watch watch;
    ignition_sweep history={};
    snapshot s={};
    s.page=IGNITION_PAGE;
    s.recent_tires=SNAPSHOT_DME_MOST;
    s.updated=63ull<<CYL1;
    for(unsigned i=0;i<6;++i) put(&s,CYL1+i,i==2?1:10);
    // Stats keeps the Ignition subscription but does not acknowledge its alerts.
    for(unsigned t=1000;t<=2000;t+=1000) {
        s.time=t;
        for(unsigned i=0;i<6;++i) record_cylinder(&history,&s,CYL1+i,t);
        s.ignition.hold=2000;
        s.ignition_load=IGN_LOAD_PAIRED;
        watch.observe(s);
        assert(watch.redAlert(t)==(t==2000));
    }
    assert(watch.hasRetard(2) && watch.retard(2)==-9);
    assert(watch.redAlert(6000));
    watch.seen(IGNITION_PAGE,6000);
    assert(!watch.redAlert(6000));
}

int main() {
    checkStatsIgnitionAlert();
    checkTemperaturePeaks();
    drive::Watch flow;
    assert(!flow.has(drive::FUEL_FLOW_MAX));
    flow.observe(read(100,FUEL_FLOW,0,INTAKE_PAGE));
    assert(flow.has(drive::FUEL_FLOW_MAX) && flow.peak(drive::FUEL_FLOW_MAX)==0);
    flow.observe(read(200,FUEL_FLOW,78.4,INTAKE_PAGE));
    flow.observe(read(300,FUEL_FLOW,6.2,INTAKE_PAGE));
    snapshot invalid=read(400,FUEL_FLOW,115,INTAKE_PAGE);
    invalid.valid=0;
    flow.observe(invalid);
    assert(flow.peak(drive::FUEL_FLOW_MAX)==78.4);
    flow.reset();
    assert(!flow.has(drive::FUEL_FLOW_MAX));
    snapshot carried=read(500,FUEL_FLOW,78.4,INTAKE_PAGE);
    carried.updated=0;
    flow.observe(carried);
    assert(!flow.has(drive::FUEL_FLOW_MAX));
    checkPressureContinuity();
    checkPressureBreaks();
    checkPeakResetWhileRunning();
    checkMargin();
    checkShutdownPressure();
    checkStart();
    checkMarkers();
    checkViewedRedRecovery();
    checkIgnition();
    checkLoadContinuity();
    checkLoadFilter();
    checkEnetFilter();
    checkBarPeaks();
    puts("PASS: drive peaks from every completed read, paired pressure margins, latched tab markers, confirmed ignition deviations and the bar peaks");
}
