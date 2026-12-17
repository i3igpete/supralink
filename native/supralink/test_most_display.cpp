// Replay collector pipe frames with an independent 33 ms display timer.
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include "reading_hold.h"
#include "ignition_sweep.h"

int main(int argc,char** argv) {
    assert(argc==4);
    unsigned page=std::atoi(argv[1]);
    const unsigned destination=std::atoi(argv[2]);
    const uint64_t shared=page==INTAKE_PAGE || destination==INTAKE_PAGE ? BIT(AFR) : BIT(PRESSURE);
    const uint64_t switchAt=100000u+std::atoi(argv[3]);
    uint64_t tick=100000,acquired=0;
    ReadingHold hold;
    snapshot latest={},s;
    bool selected=false;
    while(std::fread(&s,sizeof s,1,stdin)==1) {
        while(tick<s.time) {
            if(page==IGNITION_PAGE) {
                snapshot out=latest;
                const uint64_t all=63ull<<CYL1;
                const uint64_t stale=hold.display(out,tick);
                if(acquired) {
                    assert(out.ignition.hold<=2000);
                    assert((out.valid & all)==all && !(stale & all));
                    assert(comparable_cylinders(&out,tick)==63);
                }
                tick+=33;
                continue;
            }
            if(!selected && tick>=switchAt) {
                assert(acquired & shared);
                hold.selectPage(destination,tick);
                page=destination;
                acquired&=page_channels(page);
                selected=true;
            }
            snapshot out=latest;
            const uint64_t stale=hold.display(out,tick);
            if((out.valid & acquired)!=acquired) {
                std::fprintf(stderr,"missing mask %llx at %llu on page %u\n",
                             (unsigned long long)(acquired & ~out.valid),(unsigned long long)tick,page);
                return 1;
            }
            // During an ordinary Overview visit the observed cadence
            // should keep all healthy values fresh between replies.
            if(page==OVERVIEW_PAGE && !selected) assert(!(stale & acquired));
            if(page==OIL_PAGE && !selected) assert(!(stale & acquired & COOLING_BITS));
            tick+=33;
        }
        if(s.page==page) {
            hold.observe(s);
            // A successful destination read must replace any carried STALE flag.
            snapshot received=s;
            const uint64_t fresh=s.updated & s.valid & page_channels(page);
            assert(!(hold.display(received,s.time) & fresh));
            assert((received.valid & fresh)==fresh);
            uint64_t monitored=page==OVERVIEW_PAGE ? page_channels(page) :
                               page==INTAKE_PAGE ? BIT(AFR)|BIT(FUEL_FLOW) : BIT(PRESSURE);
            if(page==OIL_PAGE) monitored|=COOLING_BITS;
            if(page==IGNITION_PAGE) monitored=63ull<<CYL1;
            acquired|=s.valid & s.updated & monitored;
        } else {
            hold.observeOutgoing(s);
        }
        latest=s;
    }
    if(page==IGNITION_PAGE) {
        assert(acquired && !comparable_cylinders(&latest,tick+5000));
        assert(hold.display(latest,tick+5000) & acquired || !(latest.valid & acquired));
        return 0;
    }
    assert(selected && latest.page==destination && (acquired & shared));
}
