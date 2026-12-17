/* Run the production scheduler with a deterministic clock and one successful
 * DME reply per request. Simulated time advances only at waits and exchanges. */
#define _POSIX_C_SOURCE 200809L
#define main collector_main
#define poll fixture_poll
#define write fixture_write
#define read fixture_read
#include "collector.c"
#undef main
#undef poll
#undef write
#undef read

#include <assert.h>

enum { START_MS=100000, RUN_MS=3600000 };
static uint64_t clock_ms=START_MS;
static unsigned reply_ms, switch_ms, next_page;
static int stream_frames, selected, singles, variable, outlier;

volatile sig_atomic_t diag_running=1;

uint64_t bd_mono_ms(void) { return clock_ms; }
int fixture_poll(struct pollfd *fds,nfds_t count,int timeout) {
    const char *fault=getenv("TEST_IGNITION_FAULT");
    int returning=selected==1 && fault && !strcmp(fault,"stats-lift") && clock_ms-START_MS>=300;
    if(count && stream_frames && ((!selected && clock_ms-START_MS>=switch_ms) || returning)) {
        fds->revents=POLLIN;
        return 1;
    }
    clock_ms+=timeout;
    return 0;
}
ssize_t fixture_read(int fd,void *data,size_t size) {
    assert(fd==0 && size==1 && selected<2);
    *(unsigned char*)data=selected ? CONTROL_PART_LOAD : (unsigned char)next_page;
    ++selected;
    return 1;
}
ssize_t fixture_write(int fd,const void *data,size_t size) {
    const struct snapshot *s=data;
    assert(fd==1 && size==sizeof *s);
    if(s->page==IGNITION_PAGE && (s->updated & (63ull<<CYL1))) {
        if(!(s->valid & s->updated)) assert(!s->ignition.time);
        else if(s->updated==(63ull<<CYL1)) assert(s->ignition.time==s->time);
        else if(reply_ms>25) assert(!s->ignition.time);
    }
    if(stream_frames) {
        assert(fwrite(s,size,1,stdout)==1);
        if(clock_ms-START_MS>=switch_ms+30000) diag_running=0;
        return size;
    }
    printf("%llu %llu %llu\n",(unsigned long long)(s->time-START_MS),
           (unsigned long long)s->updated,(unsigned long long)s->valid);
    if(clock_ms-START_MS>=(variable ? 90000 : RUN_MS)) diag_running=0;
    return size;
}
void diag_link_tick(struct diag_link *link) { (void)link; }
int diag_link_on_most(const struct diag_link *link) { return link->on_most; }
int diag_link_request(struct diag_link *link,unsigned ecu,const unsigned char *req,unsigned size,
                      const unsigned char *prefix,unsigned prefix_size,unsigned char *reply,
                      unsigned capacity,unsigned timeout,unsigned *negative) {
    (void)timeout; *negative=0;
    link->request_timed_out=0;
    assert(ecu==0x12 && size>=3 && size%2 && req[0]==0x22);
    assert(prefix_size==(size==3 ? 3u : 1u) && prefix[0]==0x62);
    if(size>3) assert(!singles);
    const char *fault=getenv("TEST_IGNITION_FAULT");
    static unsigned trials, silent, context;
    int extended=size==11 && req[1]==0x56;
    if(extended || (size==5 && req[1]==0x48 && req[3]==0x58)) {
        assert(!memcmp(req+size-4,"\x48\x07\x58\x13",4));
        ++context;
        if(fault && (!strcmp(fault,"load-timeout") || !strcmp(fault,"load-repeat"))) {
            static uint64_t retry;
            assert(clock_ms>=retry);
            if(context==1 || !strcmp(fault,"load-repeat")) {
                clock_ms+=2000;
                link->request_timed_out=1;
                retry=clock_ms+(context<4 ? 4000u<<(context-1) : 30000u);
                return -3;
            }
        }
        if(fault && !strcmp(fault,"load-busy") && context<=3) {
            clock_ms+=reply_ms;
            *negative=0x21;
            return -2;
        }
        if(fault && (!strcmp(fault,"reject-context") || !strcmp(fault,"disconnect"))) {
            assert(context==1);
            clock_ms+=reply_ms;
            *negative=0x31;
            return -2;
        }
    }
    static uint64_t last_timeout;
    if(fault && !strcmp(fault,"silent") && size>3) {
        ++silent;
        if(silent>3) assert(clock_ms-last_timeout>=4000 && size==13);
        last_timeout=clock_ms+2000;
        clock_ms+=2000;
        link->request_timed_out=1;
        return -3;
    }
    if(fault && ((!strcmp(fault,"disconnect") && size==7) ||
                 (!strcmp(fault,"disconnect-context") && extended && context==1))) {
        static int lost;
        assert(!lost);
        lost=1;
        return -1;
    }
    int inject=fault && size==(!strcmp(fault,"summary-busy")?11u:13u) &&
               ++trials==(!strcmp(fault,"first-busy")?1u:16u);
    if(size==13 && fault && (!strcmp(fault,"refusal") || !strcmp(fault,"repeated-timeout"))) {
        if(!strcmp(fault,"refusal")) {
            assert(trials==1);
            clock_ms+=reply_ms;
            *negative=0x31;
            return -2;
        }
        if(trials>3) assert(clock_ms-last_timeout>=4000);
        last_timeout=clock_ms+2000;
        clock_ms+=2000; /* MOST_WAIT_MIN_MS */
        link->request_timed_out=1;
        return -3;
    }
    if(size==13 && fault && (((!strcmp(fault,"boot-busy") || !strcmp(fault,"bad-pass")) && trials<=3) ||
       (!strcmp(fault,"boot-long") && trials<=5))) {
        clock_ms+=reply_ms;
        *negative=0x21;
        return -2;
    }
    if(size==13 && fault && !strncmp(fault,"mixed",5) && trials<=3) {
        if(trials==(unsigned)(fault[5]-'0')) {
            clock_ms+=2000;
            link->request_timed_out=1;
            return -3;
        }
        clock_ms+=reply_ms;
        *negative=0x21;
        return -2;
    }
    if(size==13 && fault && !strcmp(fault,"boot-timeout") && trials<=3) {
        clock_ms+=2000;
        link->request_timed_out=1;
        return -3;
    }
    if(inject && (!strcmp(fault,"first-busy") || !strcmp(fault,"busy") || !strcmp(fault,"summary-busy"))) {
        clock_ms+=reply_ms;
        *negative=0x21;
        return -2;
    }
    if(inject && !strcmp(fault,"timeout")) {
        clock_ms+=2000; /* MOST_WAIT_MIN_MS */
        link->request_timed_out=1;
        return -3;
    }
    if((size==7 || extended) && req[1]==0x56 && req[2]==0x24 && getenv("TEST_NO_SUMMARY")) {
        clock_ms+=reply_ms;
        *negative=0x31;
        return -2;
    }
    reply[0]=0x62;
    unsigned pos=1;
    for(unsigned k=1;k<size;k+=2) {
        unsigned i=0;
        if(req[k]==0x58 && req[k+1]==0x13) {
            reply[pos++]=0x58;
            reply[pos++]=fault && !strcmp(fault,"bad-context") ? 0x12 : 0x13;
            reply[pos++]=fault && !strcmp(fault,"stats-lift") ? (size==5 ? 17 : 100) :
                         context==3 ? 17 : context==4 ? 255 : 100;
            continue;
        }
        while(i<COUNT(channels) && channels[i].id!=256u*req[k]+req[k+1]) ++i;
        assert(i<COUNT(channels));
        const struct scalar *r=&channels[i];
        assert(pos+2+r->bytes<=capacity);
        memcpy(reply+pos,req+k,2);
        pos+=2;
        memset(reply+pos,0,r->bytes);
        if(r->channel==RPM && size>3 && req[size-1]==0x13) {
            /* Half-RPM counts. Cross both edges while keeping filling high
             * except for the lift and unavailable samples on turns 3 and 4. */
            static const unsigned speeds[]={1500,6000,8000,8000,14000,14001,5999,8000};
            unsigned raw=context && context<=COUNT(speeds) ? speeds[context-1] : 8000;
            if(fault && !strcmp(fault,"stats-lift")) raw=8000;
            reply[pos]=(unsigned char)(raw>>8);
            reply[pos+1]=(unsigned char)raw;
        }
        if(fault && !strcmp(fault,"boot-missing") && size==13 && trials<=3 && r->channel==CYL3)
            memset(reply+pos,0xff,2);
        if(size==3 && fault && !strcmp(fault,"bad-pass") && r->channel==CYL3) {
            static int missed;
            if(!missed++) memset(reply+pos,0xff,2);
        }
        if(inject && r->channel==CYL3) {
            if(!strcmp(fault,"missing")) memset(reply+pos,0xff,2);
            if(!strcmp(fault,"malformed")) reply[pos-1]^=1;
        }
        if(fault && !strcmp(fault,"late-outlier") && size==13 &&
           ((trials>=4 && r->channel==CYL3) || (trials==5 && r->channel==CYL4)))
            reply[pos+1]=100;
        if(fault && !strcmp(fault,"stats-lift") && size==13 &&
           clock_ms-START_MS>=120 && clock_ms-START_MS<240 && r->channel!=CYL3)
            reply[pos+1]=100;
        if(outlier && size>3 && r->channel==CYL3) reply[pos+1]=100;
        if(r->channel==AFR) reply[pos]=0x10;
        if(r->channel==COOLANT) reply[pos]=0x0e;
        if(r->channel==PRE_THROTTLE) reply[pos]=0x30;
        pos+=r->bytes;
    }
    /* Cross the old fast/slow boundary twice without changing pages.
     * In the middle, a valid two-value reply costs more than two singles. */
    const uint64_t elapsed=clock_ms-START_MS;
    if(variable && elapsed>=30000 && elapsed<60000)
        clock_ms+=size>3 ? 110 : 50;
    else clock_ms+=reply_ms;
    return (int)pos;
}
void diag_link_init(struct diag_link *link,const struct diag_link_cfg *cfg) {
    (void)link; (void)cfg; abort();
}
int diag_link_try_most(struct diag_link *link) { (void)link; abort(); }
void diag_link_drop(struct diag_link *link) { (void)link; abort(); }
int diag_hsfz_exchange(int fd,unsigned ecu,const unsigned char *req,unsigned n,
                       const unsigned char *prefix,unsigned pn,unsigned char *reply,
                       unsigned cap,unsigned timeout,unsigned *negative) {
    (void)fd; (void)ecu; (void)req; (void)n; (void)prefix; (void)pn;
    (void)reply; (void)cap; (void)timeout; (void)negative; abort();
}

int main(int argc,char **argv) {
    if(argc!=4 && argc!=6) return 2;
    singles=!strcmp(argv[3],"single");
    variable=!strcmp(argv[3],"variable");
    outlier=!strcmp(argv[3],"outlier");
    if(!singles && !variable && !outlier && strcmp(argv[3],"group")) return 2;
    if(argc==6) {
        stream_frames=1;
        next_page=(unsigned)atoi(argv[4]);
        switch_ms=(unsigned)atoi(argv[5]);
    }
    struct page_subscription page={0};
    page.page=(unsigned)atoi(argv[1]);
    page.full_load=outlier;
    reply_ms=(unsigned)atoi(argv[2]);
    if(page.page>LAST_PAGE || !reply_ms) return 2;
    /* Write the visible channel definitions for the same code revision. */
    for(unsigned i=0;i<COUNT(channels);++i) {
        const struct scalar *r=&channels[i];
        if(!stream_frames && (watch_channels(1)&~page_channels(page.page)&BIT(r->channel)))
            printf("W %u %04X 0\n",r->channel,r->id);
        if(!stream_frames && (page_channels(page.page)&BIT(r->channel)) && r->target==0x12)
            printf("D %u %04X %u\n",r->channel,r->id,most_interval(page.page,r));
    }
    struct diag_link link={0};
    link.on_most=1;
    struct most_probe probe={0};
    unsigned disabled=singles ? ~0u : 0;
    uint64_t retry=0;
    int result=collect(&link,gateway_target(),getppid(),&page,1,&disabled,&probe,&retry);
    if(result==COLLECT_RETRY && getenv("TEST_IGNITION_FAULT") && !strncmp(getenv("TEST_IGNITION_FAULT"),"disconnect",10))
        return collect(&link,gateway_target(),getppid(),&page,2,&disabled,&probe,&retry);
    return result;
}
