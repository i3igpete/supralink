/* Host only. A single synthetic read through the production one-shot path. */
#define _POSIX_C_SOURCE 200809L
#include "diag_link.h"
#include <stdio.h>
#include <string.h>

int main(void) {
    static const unsigned char request[] = {0x22, 0xf1, 0x90};
    static const unsigned char expected[] = {0x62, 0xf1, 0x90, 0x58};
    const struct diag_link_cfg cfg = {"127.0.0.1", 46801, DIAG_HSFZ, DIAG_ONESHOT, NULL, 0};
    struct diag_link link;
    unsigned char reply[16];
    unsigned negative;
    int status = 2;
    diag_link_signals();
    diag_link_init(&link, &cfg);
    if (diag_link_reserve_oneshot(&link) && diag_running && diag_link_up(&link)) {
        int n = diag_link_request(&link, 0x12, request, sizeof request, expected, 3,
                                  reply, sizeof reply, 500, &negative);
        if (n == (int)sizeof expected && !memcmp(reply, expected, sizeof expected)) status = 0;
        else if (!diag_running) status = 3;
        else if (link.request_timed_out) status = 4;
        else status = 5;
    }
    diag_link_close(&link);
    return status;
}
