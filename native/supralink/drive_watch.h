#ifndef SUPRALINK_DRIVE_WATCH_H
#define SUPRALINK_DRIVE_WATCH_H
#include "ignition_sweep.h"
#include "factory_tires.h"
#include "value_limits.h"

// Drive peaks and the warning markers of the footer tabs. Every completed
// read counts, whichever page asked for it: the collector also reads the
// watched values of pages that are not on screen (dashboard.h), so a peak or a
// warning on another tab is kept for the rest of the drive. A drive lasts from
// the plugin start, normally the head unit start, until Options > Reset peaks.
namespace drive {
// Peak markers use successfully updated readings, including turbo pump speed and fan request.
enum Peak { OIL_MAX, COOLANT_MAX, TRANS_MAX, INTAKE_MAX, RADIATOR_MAX, MARGIN_MIN,
            RPM_MAX, OUTSIDE_MAX, MANIFOLD_MAX, PUMP_MAX, FAN_REQUEST_MAX, PRE_THROTTLE_MAX, FUEL_TEMP_MAX, FUEL_FLOW_MAX, PEAKS };
// Footer tabs with limits: Home (gearbox), Oil & Cooling, Intake, Cylinders.
enum { TABS=4 };
enum { RUNNING_RPM=500, PAIR_MS=400, ALERT_MS=3000 };
// Oil pressure marks a tab only once it stays low for PRESSURE_HOLD_MS. In the
// first START_GRACE_MS after the engine starts, the engine flares above idle
// while the pressure is still building, so only the fixed 1.5 bar floor counts.
enum { PRESSURE_HOLD_MS=1000, START_GRACE_MS=10000 };
// How long a reading stays current for the markers. On a busy link a watched
// temperature can be read only every few seconds.
inline unsigned expiry(unsigned ch) { return ch==PRESSURE || ch==RPM ? 3000 : 20000; }

class Watch {
    uint64_t at[CHANNELS], sweepAt, marginAt, engineSince, pressureSince;
    unsigned pressureLink;
    double value[CHANNELS], peakValue[PEAKS], retardValue[6], margin, marginPressure;
    struct Warnings {
        uint64_t red;
        bool amber;
        Warnings():red(0),amber(false) {}
        void add(unsigned ch,unsigned band) {
            if(band==4) red|=BIT(ch);
            if(band==3) amber=true;
        }
        unsigned worst(uint64_t viewed=0) const { return (red & ~viewed)?4:amber?3:0; }
    };
    Warnings sweepWarnings, pendingWarnings;
    double pendingMin[6];
    unsigned pendingSet, loadLink, loadVisit;
    uint64_t loadAt, previousSweep;
    unsigned loadWindow, pendingColor;
    bool paired, onMost, recording;

    void clearLoad() {
        pendingColor=0;
        loadAt=previousSweep=0;
        pendingSet=0;
        pendingWarnings=Warnings();
        loadWindow=IGN_LOAD_MS;
        paired=recording=false;
    }
    void commitIgnition(uint64_t now) {
        recording=pendingSet!=0;
        sweepWarnings=pendingWarnings;
        sweepAt=now;
        for(unsigned i=0;i<6;++i) if(pendingSet & (1u<<i)) {
            if(!(retardSet & (1u<<i)) || pendingMin[i]<retardValue[i]) {
                retardValue[i]=pendingMin[i];
                retardSet|=1u<<i;
                ++revisionCount;
            }
        }
        pendingSet=0;
        pendingWarnings=Warnings();
    }
    void hsfzIgnition(const snapshot& s) {
        const ignition_comparison& g=s.ignition;
        if(s.link_generation!=loadLink || s.page_generation!=loadVisit ||
           (s.ignition_load & IGN_LOAD_RESET)) {
            loadAt=0;
            pendingColor=0;
            if(s.link_generation!=loadLink) sweepWarnings=Warnings();
        }
        loadLink=s.link_generation;
        loadVisit=s.page_generation;
        const uint64_t cylinders=63ull<<CYL1;
        const bool freshGroup=(s.ignition_load & ~IGN_LOAD_RESET)==IGN_LOAD_PAIRED && (s.updated & cylinders)==cylinders &&
                              (s.valid & cylinders)==cylinders && g.time && s.time>=g.time &&
                              s.time-g.time<=IGNITION_MAX_AGE_MS;
        const bool previousLoaded=loadAt && g.time>loadAt && g.time-loadAt<=IGNITION_MAX_AGE_MS;
        if(s.updated & cylinders) {
            loadAt=freshGroup ? g.time : 0;
            if(!loadAt) sweepWarnings=Warnings();
        }
        if(freshGroup && g.time!=sweepAt && g.comparable) {
            pendingColor=0;
            sweepWarnings=Warnings();
            sweepAt=g.time;
            for(unsigned i=0;i<6;++i) {
                if(!(g.comparable & (1u<<i))) continue;
                const double d=g.deviation[i];
                // A candidate from idle cannot confirm a loaded outlier.
                if(!previousLoaded && (d>=3 || d<=-3)) {
                    pendingColor|=1u<<i;
                    continue;
                }
                if(!(retardSet & (1u<<i)) || d<retardValue[i]) {
                    retardValue[i]=d; retardSet|=1u<<i; ++revisionCount;
                }
                sweepWarnings.add(CYL1+i,limits::ignition(d));
            }
        }
    }
    void mostIgnition(const snapshot& s) {
        const ignition_comparison& g=s.ignition;
        const unsigned event=s.ignition_load & ~IGN_LOAD_RESET;
        const bool together=event==IGN_LOAD_PAIRED;
        const bool disconnected=loadLink!=s.link_generation;
        if(disconnected || loadVisit!=s.page_generation ||
           (s.ignition_load & IGN_LOAD_RESET) || event==IGN_LOAD_OFF) clearLoad();
        // A new page cancels pending work, not a confirmed warning.
        if(disconnected || event==IGN_LOAD_OFF) sweepWarnings=Warnings();
        loadLink=s.link_generation;
        loadVisit=s.page_generation;
        if(event==IGN_LOAD_START) {
            // Only the preceding cadence can qualify this interval. Allow
            // one extra confirmation turn in the next four-turn rotation.
            const uint64_t gap=!paired && loadAt && s.time>=loadAt ? s.time-loadAt : 0;
            if(gap && gap<=loadWindow) commitIgnition(s.time);
            else clearLoad();
            // At most 600 ms from any sweep to the nearer load sample.
            if(gap && gap<=IGN_LOAD_WINDOW_MAX) {
                loadWindow=(unsigned)(gap+gap/4);
                if(loadWindow<IGN_LOAD_MS) loadWindow=IGN_LOAD_MS;
                if(loadWindow>IGN_LOAD_WINDOW_MAX) loadWindow=IGN_LOAD_WINDOW_MAX;
            }
            loadAt=s.time;
            return;
        }
        const uint64_t cylinders=63ull<<CYL1;
        if(!(s.updated & cylinders)) return;
        if(!g.time || s.time<g.time || s.time-g.time>IGNITION_MAX_AGE_MS ||
           (s.valid & cylinders)!=cylinders) {
            clearLoad();
            return;
        }
        if(g.time==previousSweep) return;
        if(together) {
            if(!paired || !previousSweep || g.time<previousSweep ||
               g.time-previousSweep>comparison_lifetime(&g)) clearLoad();
            paired=true;
            loadAt=g.time;
        } else if(paired || !loadAt || g.time<loadAt || s.time<loadAt ||
                  s.time-loadAt>IGN_LOAD_WINDOW_MAX) {
            clearLoad();
            return;
        }
        for(unsigned i=0;i<6;++i) {
            const unsigned bit=1u<<i;
            if(!(g.comparable & bit)) continue;
            const double d=g.deviation[i];
            // The display's confirmation may have started before tip-in.
            if(!previousSweep && (d>=3 || d<=-3)) continue;
            if(!(pendingSet & bit) || d<pendingMin[i]) pendingMin[i]=d;
            pendingSet|=bit;
            pendingWarnings.add(CYL1+i,limits::ignition(d));
        }
        previousSweep=g.time;
        if(together) commitIgnition(s.time);
    }
    uint64_t viewedRed[TABS];
    unsigned peakSet, retardSet, latched[TABS];
    unsigned revisionCount;

    bool current(unsigned ch,uint64_t now) const {
        return at[ch] && now>=at[ch] && now-at[ch]<=expiry(ch);
    }
    bool keep(Peak p,double v,bool lowest=false) {
        if((peakSet & (1u<<p)) && (lowest ? v>=peakValue[p] : v<=peakValue[p])) return false;
        peakValue[p]=v; peakSet|=1u<<p; ++revisionCount;
        return true;
    }
    void raise(Peak p,unsigned ch,uint64_t fresh) {
        if(fresh & BIT(ch)) keep(p,value[ch]);
    }
    bool running(uint64_t now) const { return current(RPM,now) && value[RPM]>=RUNNING_RPM; }
    bool settled(uint64_t now) const {
        return engineSince && now>=engineSince && now-engineSince>=START_GRACE_MS;
    }
    // The oil pressure band as read, before PRESSURE_HOLD_MS.
    unsigned pressureBand(uint64_t now) const {
        if(!current(PRESSURE,now) || !running(now) || at[PRESSURE]<engineSince) return 0;
        const bool modelled=marginAt==at[PRESSURE];
        return limits::oilPressure(value[PRESSURE],modelled,margin,0);
    }
    static unsigned higher(unsigned a,unsigned b) { return a>b ? a : b; }

    Warnings warnings(unsigned tab,uint64_t now) const {
        const limits::Settings& lim=limits::current();
        Warnings result;
        switch(tab) {
        case OVERVIEW_PAGE:
            if(current(TRANS,now)) result.add(TRANS,limits::fluid(value[TRANS],lim.transHotC));
            break;
        case OIL_PAGE:
            if(current(OIL,now)) result.add(OIL,limits::fluid(value[OIL],lim.oilHotC));
            // Only a later pressure sample can complete the hold.
            if(pressureSince && at[PRESSURE]>=pressureSince &&
               at[PRESSURE]-pressureSince>=PRESSURE_HOLD_MS)
                result.add(PRESSURE,pressureBand(now));
            if(current(COOLANT,now)) result.add(COOLANT,limits::fluid(value[COOLANT],lim.coolantHotC));
            if(current(RADIATOR,now)) result.add(RADIATOR,limits::radiator(value[RADIATOR]));
            break;
        case INTAKE_PAGE:
            if(current(INTAKE,now)) result.add(INTAKE,limits::intake(value[INTAKE],0));
            break;
        case IGNITION_PAGE:
            if(sweepAt && now>=sweepAt && now-sweepAt<=ALERT_MS) return sweepWarnings;
            break;
        }
        return result;
    }

public:
    Watch():engineSince(0),revisionCount(0) { reset(); }
    void reset() {
        __builtin_memset(at,0,sizeof at);
        __builtin_memset(value,0,sizeof value);
        __builtin_memset(latched,0,sizeof latched);
        onMost=false;
        loadLink=loadVisit=0;
        clearLoad();
        // Reset peak values does not restart the engine.
        sweepAt=marginAt=pressureSince=0;
        pressureLink=0;
        peakSet=retardSet=0;
        sweepWarnings=Warnings();
        __builtin_memset(viewedRed,0,sizeof viewedRed);
        margin=marginPressure=0;
        ++revisionCount;
    }
    // Changes whenever a peak shown on a page changes.
    unsigned revision() const { return revisionCount; }

    unsigned unconfirmedColors() const { return pendingColor; }
    bool tracking(uint64_t now) const {
        if(!onMost) return loadAt && now>=loadAt && now-loadAt<=IGNITION_MAX_AGE_MS;
        return recording && loadAt && now>=loadAt && now-loadAt<=loadWindow;
    }
    void observe(const snapshot& s) {
        const uint64_t fresh=s.valid & s.updated;
        if(!s.time) return;
        // An expired warning starts a new event even if its next sample is red again.
        for(unsigned tab=0;tab<TABS;++tab)
            if(viewedRed[tab]) viewedRed[tab]&=warnings(tab,s.time).red;
        // Drop the old pair together on RPM expiry. Otherwise the first
        // returning RPM can restart a hold from the pre-gap pressure.
        if((at[RPM] && !current(RPM,s.time)) || s.link_generation!=pressureLink ||
           (s.updated & ~s.valid & (BIT(PRESSURE)|BIT(RPM)))) {
            at[PRESSURE]=at[RPM]=marginAt=pressureSince=0;
            pressureLink=s.link_generation;
        }
        // Check the previous samples before replacing them. A gap, or an
        // unpaired reading superseded by the next one, breaks continuity.
        if(!current(PRESSURE,s.time) || !running(s.time) ||
           ((fresh & BIT(PRESSURE)) && !pressureBand(s.time))) pressureSince=0;
        for(unsigned ch=0;ch<CHANNELS;++ch)
            if(fresh & BIT(ch)) { at[ch]=s.time; value[ch]=s.value[ch]; }
        raise(OIL_MAX,OIL,fresh); raise(COOLANT_MAX,COOLANT,fresh); raise(TRANS_MAX,TRANS,fresh);
        raise(INTAKE_MAX,INTAKE,fresh); raise(RADIATOR_MAX,RADIATOR,fresh);
        raise(RPM_MAX,RPM,fresh); raise(OUTSIDE_MAX,OUTSIDE,fresh);
        raise(MANIFOLD_MAX,MANIFOLD,fresh); raise(PUMP_MAX,TURBO_PUMP_ACTUAL,fresh);
        raise(FAN_REQUEST_MAX,RADIATOR_FAN_REQUEST,fresh);
        raise(PRE_THROTTLE_MAX,PRE_THROTTLE,fresh);
        raise(FUEL_TEMP_MAX,FUEL_TEMP,fresh);
        raise(FUEL_FLOW_MAX,FUEL_FLOW,fresh);
        if(fresh & BIT(RPM)) {
            if(value[RPM]<RUNNING_RPM) engineSince=at[PRESSURE]=marginAt=pressureSince=0;
            else if(!engineSince) engineSince=s.time;
        }
        // One margin from a pressure and an engine speed read together. The
        // model needs a running engine past its start; at rest the pressure is
        // simply zero.
        if((fresh & (BIT(PRESSURE)|BIT(RPM))) && current(PRESSURE,s.time) && running(s.time) &&
           settled(at[PRESSURE]) && current(OIL,s.time)) {
            const uint64_t apart=at[PRESSURE]>at[RPM] ? at[PRESSURE]-at[RPM] : at[RPM]-at[PRESSURE];
            if(apart<=PAIR_MS) {
                margin=value[PRESSURE]-limits::oilPressureFloor(value[RPM],value[OIL]);
                marginAt=at[PRESSURE];
                // At shutdown zero pressure can arrive just before zero RPM.
                // Keep the live band, but wait for a paired running RPM at or
                // after that zero before keeping it as a drive minimum.
                if((value[PRESSURE]!=0 || at[RPM]>=at[PRESSURE]) &&
                   keep(MARGIN_MIN,margin,true)) marginPressure=value[PRESSURE];
            }
        }
        const bool most=(s.recent_tires & SNAPSHOT_DME_MOST)!=0;
        if(onMost!=most) {
            clearLoad();
            sweepWarnings=Warnings();
            sweepAt=0;
            onMost=most;
        }
        if(most) mostIgnition(s);
        else hsfzIgnition(s);
        if(pressureBand(s.time)) {
            if(!pressureSince) pressureSince=at[PRESSURE];
        } else if(marginAt==at[PRESSURE] || !settled(at[PRESSURE])) {
            pressureSince=0;
        }
        for(unsigned tab=0;tab<TABS;++tab) {
            const Warnings active=warnings(tab,s.time);
            viewedRed[tab]&=active.red;
            latched[tab]=higher(latched[tab],active.worst(viewedRed[tab]));
        }
    }

    unsigned band(unsigned tab,uint64_t now) const { return warnings(tab,now).worst(); }
    // Footer marker of a tab: the worst band since the tab was last on screen.
    // blink is set while the condition is still present, and for a red value
    // until the tab is opened: a short event such as one knocking cylinder
    // must not go unnoticed while the driver looks at the road.
    unsigned marker(unsigned tab,uint64_t now,bool& blink) const {
        const unsigned active=tab<TABS ? band(tab,now) : 0;
        blink=active!=0 || (tab<TABS && latched[tab]==4);
        return tab<TABS ? higher(active,latched[tab]) : 0;
    }
    // The visible tab shows its own values.
    void seen(unsigned tab,uint64_t now) {
        if(tab<TABS) {
            latched[tab]=0;
            viewedRed[tab]=warnings(tab,now).red;
        }
    }
    // Red on any tab, now or since that tab was last opened.
    bool redAlert(uint64_t now) const {
        for(unsigned tab=0;tab<TABS;++tab) if(band(tab,now)==4 || latched[tab]==4) return true;
        return false;
    }

    bool has(Peak p) const { return (peakSet & (1u<<p))!=0; }
    double peak(Peak p) const { return peakValue[p]; }
    // The oil pressure read with the lowest margin (MARGIN_MIN).
    double lowestMarginPressure() const { return marginPressure; }
    // Most negative comparable deviation from the sweep median per cylinder.
    bool hasRetard(unsigned cylinder) const { return cylinder<6 && (retardSet & (1u<<cylinder)); }
    double retard(unsigned cylinder) const { return retardValue[cylinder]; }
};
}
#endif
