#define _POSIX_C_SOURCE 200809L
#include "diag_link.h"
#include "diagnostic_lease.h"
#include "gauge_core.h"
#include "most/dsi_client.h"
#include "most/most_link.h"
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

volatile sig_atomic_t diag_running = 1;

static int ready(int fd, short events, uint64_t deadline, int *timed_out) {
    struct pollfd p;
    int rc;
    p.fd = fd; p.events = events; p.revents = 0;
    while (diag_running) {
        uint64_t now = bd_mono_ms();
        if (now >= deadline || (rc = poll(&p, 1, (int)(deadline - now))) == 0) {
            if (timed_out) *timed_out = 1;
            return 0;
        }
        if (rc < 0 && errno == EINTR) continue;
        return rc > 0 && (p.revents & events);
    }
    return 0;
}
static int transfer(int fd, unsigned char *buf, size_t n, int sending, uint64_t deadline, int *timed_out) {
    while (n && diag_running) {
        ssize_t k;
        if (!ready(fd, sending ? POLLOUT : POLLIN, deadline, timed_out)) return 0;
        k = sending ? send(fd, buf, n, 0) : recv(fd, buf, n, 0);
        if (k < 0 && (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK)) continue;
        if (k <= 0) return 0;
        buf += k; n -= (size_t)k;
    }
    return n == 0;
}
int diag_hsfz_connect(const char *host, unsigned port) {
    struct sockaddr_in a;
    int fd, error = 0, no_delay = 1;
    socklen_t len = sizeof error;
    memset(&a, 0, sizeof a); a.sin_family = AF_INET; a.sin_port = htons((uint16_t)port);
    if (inet_pton(AF_INET, host, &a.sin_addr) != 1) return -1;
    fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return -1;
    setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &no_delay, sizeof no_delay);
    if (fcntl(fd, F_SETFL, O_NONBLOCK) < 0) { close(fd); return -1; }
    if (connect(fd, (struct sockaddr *)&a, sizeof a) < 0 && errno != EINPROGRESS) {
        close(fd); return -1;
    }
    if (!ready(fd, POLLOUT, bd_mono_ms() + 1000, NULL) ||
        getsockopt(fd, SOL_SOCKET, SO_ERROR, &error, &len) || error) {
        close(fd); return -1;
    }
    return fd;
}

/* Adapted from iDriveDeck v0.8.1 source/native/src/common/diag_link.c
 * (06931b40211482b0e99132efbc12626d4975e34a), MIT, copyright (c) 2026
 * ID6 Apps contributors. See LICENSE and licenses/idrive7-apps-LICENSE. */
static int gateway_reply(const unsigned char *p, size_t n, const unsigned char *ip) {
    static const char tag[] = "DIAGADR10";
    if (ip[0]!=169 || ip[1]!=254 || !ip[2] || ip[2]==255 ||
        n<6 || p[0] || p[1] || (size_t)(p[2]*256+p[3])!=n-6 ||
        p[4] || p[5]!=0x11) return 0;
    for (size_t i=6; i+sizeof tag-1<=n; ++i) {
        if (memcmp(p+i,tag,sizeof tag-1)) continue;
        size_t end=i+sizeof tag-1;
        if (end==n || p[end]<'0' || p[end]>'9') return 1;
    }
    return 0;
}

int diag_discover_gateway(unsigned char ip[4]) {
    static const unsigned char query[]={0,0,0,0,0,0x11};
    struct sockaddr_in dest;
    int fd=socket(AF_INET,SOCK_DGRAM,0), enable=1, found=0;
    if (fd<0) return 0;
    memset(&dest,0,sizeof dest);
    dest.sin_family=AF_INET;
    dest.sin_port=htons(6811);
    inet_pton(AF_INET,"169.254.255.255",&dest.sin_addr);
    if (setsockopt(fd,SOL_SOCKET,SO_BROADCAST,&enable,sizeof enable)==0 &&
        fcntl(fd,F_SETFL,O_NONBLOCK)==0 &&
        sendto(fd,query,sizeof query,0,(struct sockaddr *)&dest,sizeof dest)==sizeof query) {
        uint64_t until=bd_mono_ms()+600;
        /* Fail closed if the window is cut short or saturated. */
        for (unsigned i=0; i<64; ++i) {
            unsigned char reply[1025];
            struct sockaddr_in sender;
            socklen_t size=sizeof sender;
            int expired=0;
            if (!ready(fd,POLLIN,until,&expired)) {
                close(fd);
                return expired && diag_running && found;
            }
            ssize_t n=recvfrom(fd,reply,sizeof reply,0,(struct sockaddr *)&sender,&size);
            const unsigned char *addr=(const unsigned char *)&sender.sin_addr;
            if (n<0) break;
            if (n>1024 || size<sizeof sender || sender.sin_family!=AF_INET ||
                !gateway_reply(reply,(size_t)n,addr)) continue;
            if (found && memcmp(ip,addr,4)) { close(fd); return -1; }
            memcpy(ip,addr,4);
            found=1;
        }
    }
    close(fd);
    return 0;
}

/* Callers supply the UDS service, target, and response prefix. */
static int hsfz_exchange(int fd, unsigned ecu, const unsigned char *uds, unsigned uds_size,
                       const unsigned char *prefix, unsigned prefix_size,
                       unsigned char *reply, unsigned reply_size, unsigned timeout_ms,
                       unsigned *negative, int *timed_out) {
    unsigned char request[48] = {0,0,0,0,0,1,0xf4,0};
    unsigned char header[6], body[4096];
    uint64_t deadline = bd_mono_ms() + timeout_ms;
    if (uds_size > sizeof request - 8) return -1;
    request[3] = (unsigned char)(uds_size+2);
    request[7] = (unsigned char)ecu;
    memcpy(request+8,uds,uds_size);
    *negative=0;
    if (!transfer(fd,request,8+uds_size,1,deadline,timed_out)) return -1;
    while (diag_running) {
        uint32_t len;
        unsigned ctrl;
        if (!transfer(fd,header,6,0,deadline,timed_out)) return -1;
        len=((uint32_t)header[0]<<24)|((uint32_t)header[1]<<16)|((uint32_t)header[2]<<8)|header[3];
        ctrl=((unsigned)header[4]<<8)|header[5];
        if (len>sizeof body || !transfer(fd,body,len,0,deadline,timed_out)) return -1;
        if (ctrl==0x12) {
            unsigned char alive[8]={0,0,0,2,0,0x13,0,0xf4};
            if (!transfer(fd,alive,8,1,deadline,timed_out)) return -1;
            continue;
        }
        if (ctrl!=1 || len<3 || body[0]!=ecu || body[1]!=0xf4) continue;
        if (len==5 && body[2]==0x7f && body[3]==uds[0]) {
            if (body[4]==0x78) continue;
            *negative=body[4];
            return -2;
        }
        if (len-2<prefix_size || memcmp(body+2,prefix,prefix_size)) continue;
        if (len-2>reply_size) return -1;
        memcpy(reply,body+2,len-2);
        return (int)(len-2);
    }
    return -1;
}

int diag_hsfz_exchange(int fd, unsigned ecu, const unsigned char *uds, unsigned uds_size,
                       const unsigned char *prefix, unsigned prefix_size, unsigned char *reply,
                       unsigned reply_size, unsigned timeout_ms, unsigned *negative) {
    return hsfz_exchange(fd,ecu,uds,uds_size,prefix,prefix_size,reply,reply_size,timeout_ms,negative,NULL);
}

/* A DSI send has no timeout, so once MOST is in use SIGALRM's default action bounds every loop and the
 * shutdown. */
enum { LOOP_FAILS_TO_MOST = 5, MOST_OPEN_MS = 2000, MOST_RETRY_MS = 30000, MOST_WAIT_MIN_MS = 2000,
       LOOP_WATCHDOG_S = 60, STOP_WATCHDOG_S = 15, LOOP_LEASE_WAIT_MS = 300, ONESHOT_LEASE_WAIT_MS = 2000,
       MOST_YIELD_MS = 100 };
static volatile sig_atomic_t most_armed;

static void stop(int sig) {
    (void)sig;
    if (diag_running && most_armed) alarm(STOP_WATCHDOG_S); /* first signal only */
    diag_running = 0;
}

void diag_link_signals(void) {
    struct sigaction sa;
    sigset_t alarm_set;
    memset(&sa, 0, sizeof sa);
    sa.sa_handler = stop;
    sigaction(SIGINT, &sa, 0); sigaction(SIGTERM, &sa, 0);
    signal(SIGPIPE, SIG_IGN); signal(SIGALRM, SIG_DFL);
    sigemptyset(&alarm_set); sigaddset(&alarm_set, SIGALRM);
    sigprocmask(SIG_UNBLOCK, &alarm_set, 0);
}

void diag_link_init(struct diag_link *l, const struct diag_link_cfg *cfg) {
    memset(l, 0, sizeof *l);
    l->cfg = *cfg;
    if (l->cfg.transport == DIAG_MOST) l->cfg.host = 0;
    l->fd = l->lock = -1;
    l->most_usable = 1;
}

static void pause_until(uint64_t until) {
    uint64_t now;
    while (diag_running && (now = bd_mono_ms()) < until) poll(0, 0, (int)(until - now));
}

/* The lease, retrying while another worker holds it. errno is the last try's. */
static int take_lease(unsigned wait_ms) {
    uint64_t until = bd_mono_ms() + wait_ms;
    for (;;) {
        int lock = reserve_gateway();
        if (lock >= 0 || errno != EADDRINUSE || !diag_running || bd_mono_ms() >= until) return lock;
        poll(0, 0, DIAG_LEASE_POLL_MS);
    }
}

int diag_link_reserve_oneshot(struct diag_link *l) {
    if (l->lock < 0) l->lock = take_lease(ONESHOT_LEASE_WAIT_MS);
    return l->lock >= 0;
}

/* Only a background probe has a loop lease without an HSFZ connection.
 * Retire its reference before DSI close, which can outlast a one-shot. */
static void end_probe(struct diag_link *l) {
    if (l->cfg.kind != DIAG_LOOP || l->fd >= 0 || l->lock < 0) return;
    most_set_running(&diag_running, -1);
    release_gateway(&l->fd, &l->lock);
}

/* 1 when the tunnel is up. A failed open is closed here; when that close cannot stop the DSI thread, or the
 * library is missing, MOST stays off for this process. */
static int open_most(struct diag_link *l) {
    enum most_open_rc rc;
    most_armed = 1;
    alarm(LOOP_WATCHDOG_S);
    if (l->cfg.dsi_name) dsi_client_set_name(l->cfg.dsi_name);
    most_set_running(&diag_running, l->cfg.kind == DIAG_LOOP ? l->lock : -1);
    rc = most_open(MOST_OPEN_MS);
    if (rc == MOST_UP) {
        fputs(l->cfg.transport == DIAG_PREFER_MOST ? "MOST tunnel open; verifying RPM\n" : "transport: MOST\n", stderr);
        return 1;
    }
    end_probe(l);
    fprintf(stderr, "MOST open failed: %s\n", rc == MOST_NO_LIBRARY ? "no library" :
            rc == MOST_NO_TARGET ? "no target" : "no server");
    if (rc == MOST_NO_LIBRARY) l->most_usable = 0;
    alarm(STOP_WATCHDOG_S);
    if (most_close() != 0) l->most_usable = 0;
    if (diag_running) alarm(0);
    return 0;
}

int diag_link_up(struct diag_link *l) {
    int oneshot = l->cfg.kind == DIAG_ONESHOT, session = l->cfg.session && !oneshot;
    uint64_t now = bd_mono_ms();
    l->gateway_busy = 0;
    if (l->on_most) return !l->lost;
    if (l->fd >= 0) return 1;
    if (l->cfg.transport == DIAG_PREFER_MOST) {
        if (diag_link_try_most(l)) return 1;
        if (l->gateway_busy) return 0;
    }
    if (l->cfg.host && now >= l->retry_at) {
        /* Both forced ENET and Auto fallback own the gateway until TCP close.
         * A busy lease is not a transport failure. One-shots reserve separately. */
        if (!oneshot && (l->lock = reserve_gateway()) < 0) {
            l->gateway_busy = errno == EADDRINUSE;
            return 0;
        }
        l->fd = diag_hsfz_connect(l->cfg.host, l->cfg.port);
        if (l->fd < 0) {
            ++l->hsfz_fails;
            if (!oneshot) release_gateway(&l->fd, &l->lock);
            if (session) l->retry_at = bd_mono_ms()+DIAGNOSTIC_RETRY_MS;
        } else {
            l->hsfz_fails = 0;
            l->hsfz_seen = 1;
            if (session) l->lease_until = bd_mono_ms()+DIAGNOSTIC_LEASE_MS;
        }
    }
    if (l->fd >= 0) return 1;
    if (l->most_usable && !l->hsfz_seen && l->cfg.transport != DIAG_PREFER_MOST && l->cfg.transport != DIAG_HSFZ && diag_running &&
        now >= l->most_retry_at &&
        (!l->cfg.host || l->hsfz_fails >= (oneshot ? 1u : (unsigned)LOOP_FAILS_TO_MOST))) {
        l->on_most = open_most(l);
        if (l->on_most) return 1;
        if (oneshot) l->most_usable = 0;
        l->most_retry_at = bd_mono_ms()+MOST_RETRY_MS;
        l->hsfz_fails = 0;
    }
    return 0;
}

/* Only DME 0x12 has been seen through the tunnel. Loop workers hold the lease for each request and step
 * aside when a waiter showed up; a one-shot worker already holds it for the run. */
static int most_request_link(struct diag_link *l, unsigned ecu, const unsigned char *uds, unsigned n,
                             const unsigned char *prefix, unsigned pn, unsigned char *reply, unsigned cap,
                             unsigned timeout_ms, unsigned *negative) {
    size_t len = 0;
    enum most_rc rc;
    int lock = -1;
    if (l->lost) return -1;
    if (!diag_running || ecu != MOST_ECU_DME || n == 0 || n > 16) return -3;
    if (l->cfg.kind == DIAG_LOOP && l->lock < 0) {
        pause_until(l->most_yield_until);   /* a yield does not count against the 300 ms */
        if ((lock = take_lease(LOOP_LEASE_WAIT_MS)) < 0) {
            if (!l->on_most && errno == EADDRINUSE) l->gateway_busy = 1;
            return -3;
        }
    }
    rc = most_request_wait(MOST_ECU_DME, uds, n, reply, cap, &len,
                           timeout_ms > MOST_WAIT_MIN_MS ? timeout_ms : MOST_WAIT_MIN_MS);
    if (lock >= 0) {
        char waiting;
        /* Another worker asked for the lease during this request: let it in before the next one. */
        if (recv(lock, &waiting, sizeof waiting, 0) > 0) l->most_yield_until = bd_mono_ms() + MOST_YIELD_MS;
        close(lock);
    }
    if (rc == MOST_CLOSED) { l->lost = 1; return -1; }
    if (rc == MOST_TIMEOUT) l->request_timed_out = 1;
    if (rc != MOST_REPLY) {
        /* An outer route refusal or timeout counts against the tunnel.
           A busy local lease returns above, before a request reaches it. */
        if (l->on_most && l->cfg.transport == DIAG_PREFER_MOST && ++l->most_fails >= 5) return -1;
        return -3;
    }
    if (len >= 3 && reply[0] == 0x7f && reply[1] == uds[0]) { *negative = reply[2]; return -2; }
    if (len < pn || memcmp(reply, prefix, pn)) return -3;
    return (int)len;
}

int diag_link_request(struct diag_link *l, unsigned ecu, const unsigned char *uds, unsigned n,
                      const unsigned char *prefix, unsigned pn, unsigned char *reply, unsigned cap,
                      unsigned timeout_ms, unsigned *negative) {
    *negative = 0;
    l->request_timed_out = 0;
    if (l->on_most) {
        int rc = most_request_link(l, ecu, uds, n, prefix, pn, reply, cap, timeout_ms, negative);
        if (l->cfg.transport == DIAG_PREFER_MOST) {
            if (rc >= 0 || rc == -2) l->most_fails = 0;
        }
        return rc;
    }
    if (l->fd < 0) return -1;
    return hsfz_exchange(l->fd, ecu, uds, n, prefix, pn, reply, cap, timeout_ms, negative, &l->request_timed_out);
}

static void leave_most(struct diag_link *l) {
    alarm(STOP_WATCHDOG_S);
    if (most_close() != 0) l->most_usable = 0;
    if (diag_running) alarm(0);
    most_armed = 0;
    l->on_most = l->lost = 0;
    l->most_fails = 0;
    l->most_yield_until = 0;
    l->most_retry_at = bd_mono_ms() + MOST_RETRY_MS;
}

/* A one-shot worker keeps its lease for the run. */
void diag_link_drop(struct diag_link *l) {
    if (l->on_most) {
        if (l->cfg.transport == DIAG_PREFER_MOST) leave_most(l);
        return;
    }
    if (l->cfg.kind == DIAG_ONESHOT) {
        if (l->fd >= 0) close(l->fd);
        l->fd = -1;
        return;
    }
    release_gateway(&l->fd, &l->lock);
    if (l->cfg.session) l->retry_at = bd_mono_ms()+DIAGNOSTIC_RETRY_MS;
}

int diag_link_on_most(const struct diag_link *l) { return l->on_most; }
/* Retain a working HSFZ socket until a read-only RPM request confirms MOST. */
int diag_link_try_most(struct diag_link *l) {
    static const unsigned char rpm[] = {0x22, 0x48, 0x07}, prefix[] = {0x62, 0x48, 0x07};
    unsigned char reply[5];
    unsigned negative;
    if (!diag_running || l->cfg.transport != DIAG_PREFER_MOST || !l->most_usable ||
        l->on_most || bd_mono_ms() < l->most_retry_at) {
        end_probe(l);
        return 0;
    }
    if (!open_most(l)) {
        l->most_retry_at = bd_mono_ms() + MOST_RETRY_MS;
        return 0;
    }
    int n = most_request_link(l, MOST_ECU_DME, rpm, sizeof rpm, prefix, sizeof prefix,
                              reply, sizeof reply, MOST_WAIT_MIN_MS, &negative);
    end_probe(l);
    if (n != (int)sizeof reply ||
        (reply[3] == 0xff && reply[4] == 0xff)) {
        leave_most(l);
        /* Local contention at startup says nothing about tunnel health. */
        if (l->gateway_busy) l->most_retry_at = 0;
        return 0;
    }
    if (l->cfg.kind == DIAG_LOOP) release_gateway(&l->fd, &l->lock);
    l->on_most = 1;
    return 1;
}
int diag_link_lost(const struct diag_link *l) { return l->on_most && l->lost; }

int diag_link_should_yield(struct diag_link *l, uint64_t now) {
    if (l->on_most || l->fd < 0 || !l->cfg.session || l->cfg.kind != DIAG_LOOP ||
        !gateway_should_yield(l->lock, now, l->lease_until)) return 0;
    release_gateway(&l->fd, &l->lock);
    l->retry_at = now+DIAGNOSTIC_YIELD_MS;
    return 1;
}

void diag_link_tick(struct diag_link *l) {
    if (l->on_most) alarm(diag_running ? LOOP_WATCHDOG_S : STOP_WATCHDOG_S);
}

void diag_link_close(struct diag_link *l) {
    release_gateway(&l->fd, &l->lock);
    if (most_armed) {
        alarm(STOP_WATCHDOG_S);
        if (most_close() == 0 && diag_running) alarm(0);
    }
    l->on_most = 0;
}
