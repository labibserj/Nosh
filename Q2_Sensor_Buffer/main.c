/*
 * Q2 - Sensor data buffer simulation
 * ----------------------------------
 * Single-file ANSI C, runs as-is on any online compiler
 * (tested target: https://www.programiz.com/c-programming/online-compiler/).
 *
 * WHAT IT MODELS
 *   Task A ("timer ISR")  : every 1 s, a sensor generates a RANDOM number
 *                           (0..5) of RANDOM bytes and appends them to a
 *                           globally accessible data structure.
 *   Task B ("consumer")   : every 10 s it wakes, and IF at least 50 bytes
 *                           are buffered, it prints the LATEST 50 bytes in
 *                           hex and deletes those 50 bytes from the buffer.
 *
 * WHY A LOOP INSTEAD OF REAL THREADS/TIMERS
 *   Online compilers run plain single-threaded C in a sandbox; hardware
 *   timers, signals (SIGALRM) and POSIX threads are either unavailable or
 *   time-unreliable there. So a deterministic virtual clock (1 loop pass =
 *   1 simulated second) reproduces the exact behaviour required by the spec
 *   and runs identically everywhere. A real timer/ISR variant is provided
 *   separately in bonus_realtimer.c for reference.
 *
 * See README.md for the full list of assumptions.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>

/* ===================== Tunable parameters (assumptions) ===================== */
#define SIM_SECONDS      60   /* total simulated runtime                        */
#define PRODUCE_PERIOD    1   /* sensor produces every 1 s                       */
#define CONSUME_PERIOD   10   /* consumer wakes every 10 s                       */
#define MAX_BYTES_PER_S   5   /* sensor adds a random 0..5 bytes each second     */
#define PRINT_THRESHOLD  50   /* must have >= 50 bytes buffered to print          */
#define PRINT_COUNT      50   /* number of (latest) bytes printed & deleted      */
#define BUF_CAP         256   /* bounded capacity of the global structure        */
/* #define FIXED_SEED 12345     // uncomment for a reproducible run               */

/* ===================== Globally accessible data structure =================== */
/* Linear FIFO byte store: data[0] = oldest ... data[count-1] = newest.          */
typedef struct {
    uint8_t data[BUF_CAP];
    size_t  count;
} SensorBuffer;

static SensorBuffer g_buf = { .count = 0 };

/* Append one byte. If full, drop the OLDEST byte (ring-style overflow) so the
 * structure stays bounded and always keeps the most recent data.               */
static void buffer_push(uint8_t b)
{
    if (g_buf.count >= BUF_CAP) {
        memmove(g_buf.data, g_buf.data + 1, BUF_CAP - 1);
        g_buf.count = BUF_CAP - 1;
    }
    g_buf.data[g_buf.count++] = b;
}

/* ---- Task A : "timer ISR" fired once per simulated second ---- */
static void sensor_tick(int t)
{
    int n = rand() % (MAX_BYTES_PER_S + 1);          /* 0..5 inclusive */
    int i;
    for (i = 0; i < n; i++)
        buffer_push((uint8_t)(rand() & 0xFF));

    printf("[t=%2ds] sensor produced %d byte(s)  -> buffer holds %zu\n",
           t, n, g_buf.count);
}

/* ---- Task B : consumer, fired every CONSUME_PERIOD seconds ---- */
static void consumer_tick(int t)
{
    if (g_buf.count >= PRINT_THRESHOLD) {
        size_t start = g_buf.count - PRINT_COUNT;    /* index of latest 50 */
        size_t i;

        printf("[t=%2ds] >>> %zu bytes buffered. Printing LATEST %d (hex):\n",
               t, g_buf.count, PRINT_COUNT);

        for (i = 0; i < PRINT_COUNT; i++) {
            printf("%02X ", g_buf.data[start + i]);
            if ((i + 1) % 16 == 0) printf("\n");
        }
        if (PRINT_COUNT % 16 != 0) printf("\n");

        g_buf.count -= PRINT_COUNT;                  /* delete the printed bytes */
        printf("[t=%2ds] <<< deleted 50; %zu older byte(s) remain\n",
               t, g_buf.count);
    } else {
        printf("[t=%2ds] consumer woke: only %zu byte(s) (<50) -> nothing printed\n",
               t, g_buf.count);
    }
}

int main(void)
{
    int t;

#ifdef FIXED_SEED
    srand((unsigned)FIXED_SEED);
#else
    srand((unsigned)time(NULL));
#endif

    printf("Sensor buffer simulation | run=%ds, produce 0..%d B/s, consume every %ds\n",
           SIM_SECONDS, MAX_BYTES_PER_S, CONSUME_PERIOD);
    printf("---------------------------------------------------------------\n");

    for (t = 1; t <= SIM_SECONDS; t++) {
        if (t % PRODUCE_PERIOD == 0) sensor_tick(t);     /* Task A */
        if (t % CONSUME_PERIOD == 0) consumer_tick(t);   /* Task B */
    }

    printf("---------------------------------------------------------------\n");
    printf("Simulation finished. %zu byte(s) left in buffer.\n", g_buf.count);
    return 0;
}
