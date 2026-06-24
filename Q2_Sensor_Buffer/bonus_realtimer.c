/*
 * Q2 - BONUS: real-timer variant (POSIX itimer + SIGALRM)
 * -------------------------------------------------------
 * This version uses an ACTUAL 1 Hz hardware-style timer (setitimer) that
 * raises SIGALRM, mirroring the embedded pattern: the signal handler plays
 * the role of the timer ISR and only sets flags / counters, while the main
 * loop ("thread") does the heavier work (produce, and the 10 s consume).
 *
 * Run it on a local machine or any POSIX environment:
 *     gcc -std=c11 -o sim_rt bonus_realtimer.c && ./sim_rt
 *
 * NOTE: online sandboxes (e.g. Programiz) often disable signals/itimers or
 * run too fast/slow for wall-clock timing, so the file you SUBMIT/run there
 * is main.c (the deterministic virtual-clock version). This file is included
 * only to show the real-ISR mapping.
 */

#define _POSIX_C_SOURCE 200809L   /* expose sigaction/setitimer under -std=c11 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <signal.h>
#include <unistd.h>
#include <sys/time.h>
#include <time.h>

#define SIM_SECONDS      60
#define CONSUME_PERIOD   10
#define MAX_BYTES_PER_S   5
#define PRINT_THRESHOLD  50
#define PRINT_COUNT      50
#define BUF_CAP         256

typedef struct {
    uint8_t data[BUF_CAP];
    size_t  count;
} SensorBuffer;

static SensorBuffer g_buf = { .count = 0 };

/* Flags set by the "ISR" (signal handler), consumed by the main loop.        */
static volatile sig_atomic_t g_seconds = 0;   /* elapsed seconds              */
static volatile sig_atomic_t g_tick     = 0;  /* a new 1 s tick is pending    */

/* Timer ISR equivalent: keep it minimal, just bump counters + raise a flag.  */
static void on_alarm(int signo)
{
    (void)signo;
    g_seconds++;
    g_tick = 1;
}

static void buffer_push(uint8_t b)
{
    if (g_buf.count >= BUF_CAP) {
        memmove(g_buf.data, g_buf.data + 1, BUF_CAP - 1);
        g_buf.count = BUF_CAP - 1;
    }
    g_buf.data[g_buf.count++] = b;
}

static void produce(int t)
{
    int n = rand() % (MAX_BYTES_PER_S + 1), i;
    for (i = 0; i < n; i++) buffer_push((uint8_t)(rand() & 0xFF));
    printf("[t=%2ds] sensor produced %d byte(s)  -> buffer holds %zu\n",
           t, n, g_buf.count);
}

static void consume(int t)
{
    if (g_buf.count >= PRINT_THRESHOLD) {
        size_t start = g_buf.count - PRINT_COUNT, i;
        printf("[t=%2ds] >>> %zu bytes buffered. Printing LATEST %d (hex):\n",
               t, g_buf.count, PRINT_COUNT);
        for (i = 0; i < PRINT_COUNT; i++) {
            printf("%02X ", g_buf.data[start + i]);
            if ((i + 1) % 16 == 0) printf("\n");
        }
        if (PRINT_COUNT % 16 != 0) printf("\n");
        g_buf.count -= PRINT_COUNT;
        printf("[t=%2ds] <<< deleted 50; %zu older byte(s) remain\n",
               t, g_buf.count);
    } else {
        printf("[t=%2ds] consumer woke: only %zu byte(s) (<50) -> nothing printed\n",
               t, g_buf.count);
    }
}

int main(void)
{
    struct sigaction sa;
    struct itimerval tv;

    srand((unsigned)time(NULL));

    /* Install the 1 Hz "timer ISR". */
    memset(&sa, 0, sizeof sa);
    sa.sa_handler = on_alarm;
    sigaction(SIGALRM, &sa, NULL);

    tv.it_value.tv_sec = 1;  tv.it_value.tv_usec = 0;     /* first fire at 1 s */
    tv.it_interval.tv_sec = 1; tv.it_interval.tv_usec = 0;/* then every 1 s    */
    setitimer(ITIMER_REAL, &tv, NULL);

    printf("Real-timer (SIGALRM @1Hz) simulation, run=%ds\n", SIM_SECONDS);
    printf("---------------------------------------------------------------\n");

    while (g_seconds < SIM_SECONDS) {
        if (g_tick) {                 /* a 1 s tick arrived */
            g_tick = 0;
            int t = (int)g_seconds;
            produce(t);
            if (t % CONSUME_PERIOD == 0) consume(t);
        }
        pause();                      /* sleep until the next signal */
    }

    printf("---------------------------------------------------------------\n");
    printf("Done. %zu byte(s) left in buffer.\n", g_buf.count);
    return 0;
}
