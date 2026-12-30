#ifndef SUPRALINK_INSTALLER_GATEWAY_H
#define SUPRALINK_INSTALLER_GATEWAY_H
#include "dashboard.h"
#include "app_identity.h"
#include "guest_io.h"

/* Local-first adaptation of iDriveDeck v0.8.1 common/diagnostic_gateway.h.
 * MIT, copyright (c) 2026 ID6 Apps contributors. See LICENSE. */
#define SUPRALINK_DEFAULT_GATEWAY "169.254.21.3"

/* v0.7.5 writes the selected dotted-decimal address and a line ending. */
static int parse_installer_gateway(const char *text,unsigned size,unsigned char ip[4]) {
    if(size && text[size-1]=='\n') --size;
    if(size && text[size-1]=='\r') --size;
    unsigned pos=0;
    for(unsigned octet=0;octet<4;++octet) {
        unsigned start=pos,value=0;
        while(pos<size && text[pos]>='0' && text[pos]<='9') {
            value=value*10+(unsigned)(text[pos++]-'0');
            if(value>255 || pos-start>3) return 0;
        }
        if(pos==start || (pos-start>1 && text[start]=='0')) return 0;
        ip[octet]=(unsigned char)value;
        if(octet<3 && (pos==size || text[pos++]!='.')) return 0;
    }
    return pos==size && ip[0]>0 && ip[0]!=127 && ip[0]<224;
}

/* A disconnected dashboard can still show the configured target. Use the
 * same precedence as the worker, including the legacy shared setting. */
static inline struct enet_target resolve_gateway(const char *local,const char *shared) {
    const char *files[]={local,shared};
    struct enet_target target;
    unsigned char fallback[4];
    parse_installer_gateway(SUPRALINK_DEFAULT_GATEWAY,sizeof SUPRALINK_DEFAULT_GATEWAY-1,fallback);
    for(unsigned i=0;i<2;++i) {
#if __STDC_HOSTED__
        FILE *file=fopen(files[i],"rb");
#else
        void *file=fopen(files[i],"rb");
#endif
        if(!file) continue;
        char text[20];
        unsigned count=fread(text,1,sizeof text,file);
        fclose(file);
        if(count<sizeof text && parse_installer_gateway(text,count,target.ip)) {
            /* Older installers wrote the default even without discovery. */
            target.source=ENET_DEFAULT;
            for(unsigned j=0;j<4;++j)
                if(target.ip[j]!=fallback[j]) target.source=ENET_CONFIGURED;
            return target;
        }
    }
    for(unsigned j=0;j<4;++j) target.ip[j]=fallback[j];
    target.source=ENET_DEFAULT;
    return target;
}
/* The worker and the stats page must agree even when no link is up. */
static inline struct enet_target gateway_target(void) {
#if defined(SUPRALINK_INSTALLER_GATEWAY)
    return resolve_gateway(SUPRALINK_APP_DIR "gateway-ip.txt","/var/opt/hmi/data/ID5/gateway-ip.txt");
#else
#if defined(VEHICLE_GATEWAY_BYTES)
    const struct enet_target target={{VEHICLE_GATEWAY_BYTES},ENET_CONFIGURED};
#elif defined(SUPRALINK_EMULATOR)
    const struct enet_target target={{160,48,199,253},ENET_CONFIGURED};
#else
    const struct enet_target target={{127,0,0,1},ENET_CONFIGURED};
#endif
    return target;
#endif
}
#endif
