# Q2 — Sensor data buffer (timer producer + periodic consumer)

A C program that simulates a sensor feeding bytes into a global buffer, and a
separate periodic task that drains the latest 50 bytes in hex.

## Files
- **`main.c`** — the program to submit / run. Pure ANSI C, no dependencies,
  runs as-is on [Programiz online C compiler](https://www.programiz.com/c-programming/online-compiler/).
- **`bonus_realtimer.c`** — reference variant using a real 1 Hz POSIX timer
  (`setitimer` + `SIGALRM`) where the signal handler plays the ISR role. Run it
  locally; online sandboxes often disable signals, which is exactly why `main.c`
  uses a deterministic virtual clock instead.

## How to run
**Programiz:** open the link above, paste `main.c`, **Run**.
**Locally:** `gcc -std=c11 -Wall -o sim main.c && ./sim`

## What it does (mapped to the spec)
1. **Timer / producer** — once per simulated second, generates a random count
   `0..5` of random bytes and appends them to a globally accessible
   `SensorBuffer` struct.
2. **Consumer** — every 10 simulated seconds it wakes; if **≥ 50** bytes are
   buffered it prints the **latest 50** in hex and **deletes those 50**;
   otherwise it prints nothing.
3. Matches the worked example: at t=10 s the buffer is < 50 → nothing printed;
   at a later 10 s multiple it exceeds 50 → latest 50 dumped and removed.

## Why a virtual clock, not threads/real timers
Online compilers run single-threaded sandboxed C; hardware timers, POSIX
threads and signal timing are unavailable or unreliable there. One loop pass =
one simulated second reproduces the required behaviour **deterministically** and
runs identically on any platform. The producer and the 10 s consumer are invoked
from that single virtual-time loop. `bonus_realtimer.c` shows the genuine
ISR + main-loop split for a real target.

## Assumptions (stated explicitly, as the brief asks)
- **"Blink/print rate" interpretation of *latest 50*:** when more than 50 bytes
  are present, the **50 most recently added** are printed and removed; any
  **older** bytes are left in the buffer (literal reading of "prints *only* the
  latest 50"). In a long run those stale bytes are bounded by the cap below.
  *Alternative:* if the intent is to discard stale data, change `buffer_push`
  overflow handling and the truncation point — noted in comments.
- **Buffer is bounded** (`BUF_CAP = 256`). On overflow the **oldest** byte is
  dropped (ring-style), so the structure can't grow without limit and always
  keeps the freshest data. (Real online runs rarely hit this with 0–5 B/s.)
- **Byte values** are random `0x00..0xFF`; **count per second** is uniform
  `0..5` inclusive.
- **Run length** is fixed at `SIM_SECONDS = 60` so output is bounded and the
  consumer fires several times. Change the macro to run longer.
- **Hex output** is space-separated, 16 bytes per line, printed oldest-to-newest
  within the 50-byte window for readability.
- **Reproducibility:** seed defaults to `time(NULL)`. Define `FIXED_SEED` to get
  identical output every run (useful for grading).
- A real `0` bytes/second is allowed (sensor idle that second) and handled.

## Sample output (abridged, seed-dependent)
```
[t=10s] sensor produced 3 byte(s)  -> buffer holds 27
[t=10s] consumer woke: only 27 byte(s) (<50) -> nothing printed
...
[t=20s] sensor produced 1 byte(s)  -> buffer holds 51
[t=20s] >>> 51 bytes buffered. Printing LATEST 50 (hex):
7D E5 57 A9 35 88 3C FA 1B D2 23 0F 77 B9 0D 06
BB 86 62 0B 57 F6 27 73 0C C1 B6 F6 73 3E 33 59
05 EA 62 EA CE 6F F0 2A 77 82 43 1C 78 86 EB 77
D3 3D
[t=20s] <<< deleted 50; 1 older byte(s) remain
```
