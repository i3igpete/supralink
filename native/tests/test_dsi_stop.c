/* Let the run loop exit while the stop call still owns the client. */
#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>
#include "most/dsi_abi.h"
#include "most/dsi_client.h"
#include "fake_dsi.h"

static pthread_barrier_t ready, stopping;
static int stopped;

int most_fake_bind(void) { return 0; }

static void run_hook(void *app) {
    (void)app;
    pthread_barrier_wait(&ready);
    pthread_barrier_wait(&stopping);
}

static int slow_stop(void *app,int unused) {
    const struct timespec delay={0,100000000};
    DSIClientStop(app,unused);
    pthread_barrier_wait(&stopping);
    nanosleep(&delay,NULL);
    __atomic_store_n(&stopped,1,__ATOMIC_RELEASE);
    return 0;
}

static void check_free(void *app) {
    assert(__atomic_load_n(&stopped,__ATOMIC_ACQUIRE));
    DSIClientFree(app);
}

static void *run_client(void *unused) {
    const dsi_handlers_t handlers={0};
    assert(dsi_client_run("supralink",&handlers,unused)==0);
    return NULL;
}

int main(void) {
    pthread_t client;
    alarm(5);
    assert(!most_dsi_bind());
    most_dsi.ClientStop=slow_stop;
    most_dsi.ClientFree=check_free;
    assert(!pthread_barrier_init(&ready,NULL,2));
    assert(!pthread_barrier_init(&stopping,NULL,2));
    fake_dsi_set_run_hook(run_hook);
    assert(!pthread_create(&client,NULL,run_client,NULL));
    pthread_barrier_wait(&ready);
    dsi_client_stop();
    assert(!pthread_join(client,NULL));
    dsi_client_stop();
    assert(fake_stop_calls==1 && fake_free_calls==1);
    puts("PASS: DSI stop finishes before client cleanup");
}
