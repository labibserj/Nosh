# Nosh — Embedded Firmware Assignment

Two independent tasks:

| | Task | Target | Folder |
|---|------|--------|--------|
| **Q1** | Switch-driven LED with low-power modes | NUCLEO-G070RB (STM32G070RB) | [`Q1_LED_Switch_LowPower/`](Q1_LED_Switch_LowPower/) |
| **Q2** | Timer-fed byte buffer + periodic hex drain | online C compiler | [`Q2_Sensor_Buffer/`](Q2_Sensor_Buffer/) |

## Repository layout
```
nosh-embedded-assignment/
├── README.md                         ← this file
├── Q1_LED_Switch_LowPower/
│   ├── README.md                     ← CubeIDE step-by-step + low-power write-up
│   ├── Core/Src/main.c               ← reference firmware (state machine + power)
│   └── docs/wiring.svg               ← pin map (all on-board, no wiring)
└── Q2_Sensor_Buffer/
    ├── README.md                     ← assumptions + sample output
    ├── main.c                        ← submit/run this on Programiz
    └── bonus_realtimer.c             ← real SIGALRM-timer reference variant
```

## Q1 in one line
B1 (PC13) cycles LD4 (PA5): OFF → 0.5 Hz → 1 Hz → 2 Hz → OFF. The MCU sits in
**STOP 1** when the LED is off (button-only wake) and **SLEEP** between 250 ms
TIM3 ticks while blinking. Full build steps and the power rationale are in the
Q1 README.

## Q2 in one line
A 1 Hz "timer" appends 0–5 random bytes/sec to a global struct; every 10 s a
consumer prints the latest 50 bytes in hex and deletes them once ≥ 50 are
buffered. Deterministic virtual clock so it runs unchanged on Programiz; a real
`setitimer`/`SIGALRM` variant is included for reference.

## Build / run quickly
- **Q1:** open in STM32CubeIDE, follow `Q1_LED_Switch_LowPower/README.md`, flash
  the Nucleo.
- **Q2:** paste `Q2_Sensor_Buffer/main.c` into Programiz and Run, or
  `gcc -std=c11 -o sim Q2_Sensor_Buffer/main.c && ./sim`.

---

### Publishing this repo
```bash
cd nosh-embedded-assignment
git init
git add .
git commit -m "Nosh embedded assignment: Q1 LED low-power + Q2 sensor buffer"
git branch -M main
git remote add origin https://github.com/labibserj/nosh-embedded-assignment.git
git push -u origin main
```
Then reply to your Nosh contact with the repo link.
