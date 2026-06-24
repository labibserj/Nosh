# Q1 — Switch & LED blinking with low-power modes (NUCLEO-G070RB)

One tactile switch cycles the user LED through four states; the MCU stays in a
low-power mode in every state.

| Button press | LED behaviour      | Toggle period |
|:------------:|--------------------|:-------------:|
| (power-on)   | OFF                | —             |
| 1st          | blink **0.5 Hz**   | 1000 ms       |
| 2nd          | blink **1 Hz**     | 500 ms        |
| 3rd          | blink **2 Hz**     | 250 ms        |
| 4th          | OFF                | —             |
| 5th          | = 1st (cycle repeats) | 1000 ms    |

> "Blink at *f* Hz" is taken as one full ON+OFF cycle per 1/*f* seconds, i.e.
> the LED **toggles** every 1/(2f) s. So 0.5 Hz → toggle each 1000 ms, etc.

## Hardware — nothing to wire

Everything is on the Nucleo board:

| Signal | Pin  | Board part | Notes |
|--------|------|------------|-------|
| LED    | PA5  | LD4 (green user LED) | active-high, push-pull output |
| Switch | PC13 | B1 (blue user button) | idles high, pressed = **falling** edge (board has the pull-up) |

See `docs/wiring.svg`. For the in-person demo just power the board over USB; no
breadboard needed.

---

## Low-power design (this is what the question is really grading)

The trick: you can't sit in a deep STOP mode *and* blink, because the normal
timers are clock-gated in STOP. So the firmware picks the deepest mode each
state can tolerate:

**OFF state → STOP 1 mode.** Nothing has to happen until the next press, so the
core, Flash and most clocks are off. The only thing kept alive is the EXTI line
on PC13, which wakes the MCU on a button press. This is the lowest-current
state (single-digit µA range on G0). After STOP the clock tree resets to HSI,
so `SystemClock_Config()` is called again on wake.

**Blink states → SLEEP mode between ticks.** A single 250 ms TIM3 interrupt is
the heartbeat; a software divider turns it into 250 / 500 / 1000 ms toggling.
Between ticks the core executes `WFI` (SLEEP): the CPU clock stops but TIM3
keeps counting and wakes it each tick. Crucially, **SysTick is suspended**
(`HAL_SuspendTick()`) before sleeping — otherwise the 1 ms HAL tick would wake
the core 1000×/s and defeat the point. The button (EXTI) also wakes SLEEP, so
presses are still instant.

Net effect: the core is awake only for the few microseconds it takes to toggle
a pin, and idle (µA–sub-mA) the rest of the time, versus a naive busy-wait/
`HAL_Delay` loop that burns full run current (~mA) continuously.

**Debounce** is done in software in the main loop (confirm the pin is still low
20 ms after the edge, then wait for release) so one physical press = exactly one
state step. The ISR only sets a flag.

> **Why not STOP during blinking too?** You can — clock a **LPTIM1 from the
> LSI** (~32 kHz) and let its autoreload interrupt wake STOP every 250 ms. That
> is even lower power. It's left as the documented "advanced variant" at the
> bottom because LPTIM's HAL start signature varies between CubeMX versions and
> STOP makes live debugging harder; the SLEEP+STOP design above is the
> demo-safe one. Switching is a ~10-line change (see end of this file).

---

## Step-by-step in STM32CubeIDE

### 1. New project
1. **File ▸ New ▸ STM32 Project**.
2. In the part selector, search **STM32G070RB** → pick the **NUCLEO-G070RB**
   board (accept "initialize all peripherals in default mode" → **No**, so you
   start clean).
3. Name it `Q1_LED_Switch_LowPower`, **Finish**. The `.ioc` (CubeMX) view opens.

### 2. Pins (Pinout & Configuration)
1. Click **PA5** → select **GPIO_Output**.
2. Click **PC13** → select **GPIO_EXTI13**.
3. **System Core ▸ GPIO**:
   - PA5: Output push-pull, No pull, Low speed. (Optional) User Label `LD4`.
   - PC13: GPIO mode **External Interrupt with Falling edge trigger**, No
     pull-up/pull-down. User Label `B1`.

> Setting the User Labels `LD4` and `B1` makes CubeMX generate the
> `LD4_Pin / LD4_GPIO_Port / B1_Pin / B1_GPIO_Port` macros used by the code.

### 3. Timer TIM3 (the 250 ms heartbeat)
1. **Timers ▸ TIM3** → Clock Source = **Internal Clock**.
2. Parameter Settings:
   - **Prescaler (PSC)** = `16000-1`
   - **Counter Period (ARR)** = `250-1`
   - (16 MHz ÷ 16000 = 1 kHz tick; ARR 250 → 250 ms update event.)
3. **NVIC Settings** tab → tick **TIM3 global interrupt**.

### 4. Interrupts / NVIC
1. **System Core ▸ NVIC**: confirm **EXTI line 4 to 15 interrupts** is enabled
   (auto-enabled when you set PC13 as EXTI) and **TIM3 global interrupt** is on.

### 5. Clock (keep it simple = low power)
1. **Clock Configuration** tab: leave **SYSCLK = HSI = 16 MHz**, no PLL.
   Lower clock = lower run current and is plenty for blinking.

### 6. Generate
1. **Project ▸ Generate Code** (or Ctrl+S on the `.ioc`).
2. This creates `Core/Src/main.c`, `stm32g0xx_it.c` (with the `TIM3_IRQHandler`
   and `EXTI4_15_IRQHandler`), the MSP file with NVIC enables, etc.

### 7. Paste the application logic
Open the generated `Core/Src/main.c` and copy the blocks from the reference
`Core/Src/main.c` in this folder into the matching markers:

- **`/* USER CODE BEGIN PV */`** → the `BlinkState` enum, `g_state`, `g_button`,
  `g_tick`, and the `k_div[]` table.
- **`/* USER CODE BEGIN PFP */`** → `static void apply_state(void);`
- **`/* USER CODE BEGIN 2 */`** → `apply_state();`
- **`/* USER CODE BEGIN WHILE */`** → the debounce + low-power block.
- **`/* USER CODE BEGIN 4 */`** → `apply_state()`, `HAL_TIM_PeriodElapsedCallback`,
  `HAL_GPIO_EXTI_Falling_Callback`.

> Keep CubeMX's own `MX_*_Init`, `SystemClock_Config`, includes and handles —
> only transplant the USER CODE blocks. The reference file shows full inits just
> so you can sanity-check yours.

### 8. Build & flash
1. **Project ▸ Build** (hammer). Should compile with 0 errors.
2. Connect the Nucleo over USB, **Run ▸ Debug** (or Run). ST-Link flashes it.
3. Press B1 and watch LD4 cycle OFF → 0.5 → 1 → 2 Hz → OFF.

### 9. (Optional) prove the low-power claim
- If your board's **IDD measurement jumper** is fitted, break it and put a µA
  meter across it; read current in OFF (STOP) vs blinking (SLEEP) vs a
  busy-wait build for comparison.
- Or quote the **STM32G070 datasheet** current tables (Run @16 MHz vs STOP 1)
  in your write-up. Mention numbers come from the datasheet, measured at the
  jumper if available.

---

## Debugging / demo gotchas (worth knowing on the day)

- In **STOP** mode the ST-Link can drop the debug connection and the board
  looks "frozen." That's expected. To single-step through STOP during dev,
  enable **Debug in Stop mode** (DBGMCU). For the demo it's irrelevant — the
  button wakes it instantly.
- If a STOP-mode build ever refuses to re-flash, use **Connect under reset**
  in the ST-Link settings (or hold the black RESET button while flashing).
- First press after power-on: the board is in STOP; the press both wakes it and
  registers as press #1. That's the intended behaviour.

---

## Advanced variant — STOP during blink (LPTIM, lowest power)

If you want STOP in every state, add **LPTIM1** in CubeMX (Clock source
**LSI**, prescaler **/32** → 1 kHz, Period **250-1** → 250 ms, autoreload-match
interrupt + NVIC). Replace the SLEEP branch with:

```c
/* blink states: STOP 1, woken by LPTIM autoreload or the button */
HAL_PWREx_EnterSTOP1Mode(PWR_STOPENTRY_WFI);
SystemClock_Config();
```

start LPTIM once in `apply_state()` for non-OFF states:

```c
HAL_LPTIM_Counter_Start_IT(&hlptim1, 250-1);  /* some HAL versions take no
                                                 2nd arg — then set Period=249
                                                 in CubeMX and drop it */
```

and move the toggle logic into `HAL_LPTIM_AutoReloadMatchCallback(&hlptim1)`
instead of `HAL_TIM_PeriodElapsedCallback`. Everything else (state machine,
divider, button handling) is unchanged.
