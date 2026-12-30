/* Redirect every vehicle socket in the installer collector to loopback.
 * Each fake reply's source address is supplied by the fixture. */
#include <assert.h>
#include <arpa/inet.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <ifaddrs.h>
#include <unistd.h>

/* Synthetic interface table. No host adapters are consulted. */
static struct ifaddrs interfaces[8];
static struct sockaddr_in addresses[8], masks[8];
static unsigned char short_masks[8][8];
static unsigned used;
static void add_interface(char *name, const char *cidr, unsigned flags) {
    unsigned i=used++, bits;
    char ip[16];
    assert(i<8 && sscanf(cidr,"%15[0-9.]/%u",ip,&bits)==2 && bits<=32);
    assert(inet_pton(AF_INET,ip,&addresses[i].sin_addr)==1);
    masks[i].sin_addr.s_addr=htonl(bits ? ~0u<<(32-bits) : 0);
    /* Supply QNX-style sa_len, family and trimmed masks. Poison padding
     * to catch a consumer treating a short mask as a full sockaddr_in. */
    unsigned char *addr=(unsigned char *)&addresses[i];
    addr[0]=16; addr[1]=AF_INET;
    unsigned bytes=(bits+7)/8;
    memset(short_masks[i],0xcc,8);
    short_masks[i][0]=4+bytes;
    memcpy(short_masks[i]+4,&masks[i].sin_addr,bytes);
    interfaces[i]=(struct ifaddrs){.ifa_name=name,.ifa_flags=flags,
        .ifa_addr=(struct sockaddr *)&addresses[i],.ifa_netmask=(struct sockaddr *)short_masks[i],
        .ifa_next=i ? &interfaces[i-1] : NULL};
}
int __wrap_getifaddrs(struct ifaddrs **out) {
    used=0;
    const unsigned up=0x43; /* UP | BROADCAST | RUNNING */
    const char *vehicle=getenv("VEHICLE");
    if (getenv("DISCONNECT") && !access(getenv("DISCONNECT"),F_OK))
        vehicle="10.20.10.10/24";
    add_interface("enet0",vehicle ? vehicle : "169.254.199.119/16",up);
    if (getenv("ALIAS")) add_interface("enet0",getenv("ALIAS"),up);
    add_interface("lan0","192.168.8.2/24",up);
    add_interface("ppp0","10.30.18.4/20",up|0x10);
    add_interface("down0","169.254.23.22/16",0);
    if (getenv("SECOND")) add_interface("other0",getenv("SECOND"),up);
    static unsigned char dl[]={8,18,1,0,6,0,0,0};
    static struct ifaddrs link, second;
    static unsigned char dl2[]={8,18,2,0,6,0,0,0};
    dl2[4]=getenv("SECOND_MEDIA") ? 131 : 6;
    second=(struct ifaddrs){.ifa_next=&interfaces[used-1],.ifa_name="other0",.ifa_addr=(struct sockaddr *)dl2};
    dl[4]=getenv("MEDIA") && !strcmp(getenv("MEDIA"),"tunnel") ? 131 : 6;
    link=(struct ifaddrs){.ifa_next=&second,.ifa_name="enet0",.ifa_addr=(struct sockaddr *)dl};
    *out=&link;
    return 0;
}
void __wrap_freeifaddrs(struct ifaddrs *list) { assert(list->ifa_next->ifa_next==&interfaces[used-1]); }
int __real_bind(int, const struct sockaddr *, socklen_t);
static struct in_addr bound_source[256];
int __wrap_bind(int fd, const struct sockaddr *address, socklen_t len) {
    struct sockaddr_in local=*(const struct sockaddr_in *)address;
    if (local.sin_port) return __real_bind(fd,address,len);
    assert(local.sin_family==AF_INET);
    assert(local.sin_addr.s_addr==addresses[0].sin_addr.s_addr ||
           (getenv("ALIAS") && local.sin_addr.s_addr==addresses[1].sin_addr.s_addr));
    assert(fd>=0 && fd<256);
    bound_source[fd]=local.sin_addr;
    local.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    return __real_bind(fd,(struct sockaddr *)&local,len);
}

FILE *__real_fopen(const char *, const char *);
FILE *__wrap_fopen(const char *path, const char *mode) {
    if (!strcmp(path, "tuning-suite")) return __real_fopen(path, mode);
    if (strstr(path, "gateway-ip.txt")) {
        const char *file = getenv(strstr(path, "Plugins/") ? "LOCAL_FILE" : "SHARED_FILE");
        return file ? __real_fopen(file, mode) : NULL;
    }
    return NULL;
}
int __real_connect(int, const struct sockaddr *, socklen_t);
int __wrap_connect(int fd, const struct sockaddr *address, socklen_t len) {
    struct sockaddr_in peer = *(const struct sockaddr_in *)address;
    assert(peer.sin_port == htons(6801));
    if (getenv("EXPECT_BIND") && !strcmp(inet_ntoa(peer.sin_addr),getenv("LIVE_IP"))) {
        struct sockaddr_in local;
        socklen_t size=sizeof local;
        assert(!getsockname(fd,(struct sockaddr *)&local,&size));
        assert(local.sin_addr.s_addr==htonl(INADDR_LOOPBACK));
        assert(fd>=0 && fd<256);
        assert(!strcmp(inet_ntoa(bound_source[fd]),getenv("EXPECT_BIND")));
    }
    fprintf(stderr, "TCP %s\n", inet_ntoa(peer.sin_addr));
    const char *stale = getenv("STALE_IP");
    if (strcmp(inet_ntoa(peer.sin_addr), getenv("LIVE_IP")) &&
        (!stale || strcmp(inet_ntoa(peer.sin_addr), stale))) {
        errno = ECONNREFUSED;
        return -1;
    }
    peer.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    peer.sin_port = htons(46801);
    return __real_connect(fd, (struct sockaddr *)&peer, len);
}
ssize_t __real_sendto(int, const void *, size_t, int, const struct sockaddr *, socklen_t);
ssize_t __wrap_sendto(int fd, const void *data, size_t n, int flags, const struct sockaddr *addr, socklen_t len) {
    struct sockaddr_in peer = *(const struct sockaddr_in *)addr;
    if (peer.sin_port == htons(6811)) {
        if (getenv("ALIAS") && getenv("VEHICLE"))
            assert(peer.sin_addr.s_addr == (addresses[0].sin_addr.s_addr | ~masks[0].sin_addr.s_addr));
        assert(n == 6 && !memcmp(data, "\0\0\0\0\0\x11", 6));
        assert(peer.sin_addr.s_addr == (addresses[0].sin_addr.s_addr | ~masks[0].sin_addr.s_addr) ||
               (getenv("ALIAS") && peer.sin_addr.s_addr == (addresses[1].sin_addr.s_addr | ~masks[1].sin_addr.s_addr)));
        peer.sin_port = htons(atoi(getenv("TEST_PORT")));
        peer.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    }
    assert(peer.sin_addr.s_addr == htonl(INADDR_LOOPBACK));
    return __real_sendto(fd, data, n, flags, (struct sockaddr *)&peer, len);
}
ssize_t __real_recvfrom(int, void *, size_t, int, struct sockaddr *, socklen_t *);
ssize_t __wrap_recvfrom(int fd, void *buf, size_t n, int flags, struct sockaddr *addr, socklen_t *len) {
    ssize_t got = __real_recvfrom(fd, buf, n, flags, addr, len);
    if (got < 4) return -1;
    struct sockaddr_in *peer = (struct sockaddr_in *)addr;
    memcpy(&peer->sin_addr, buf, 4);
    peer->sin_port = htons(6811);
    memmove(buf, (char *)buf+4, got-4);
    return got-4;
}
