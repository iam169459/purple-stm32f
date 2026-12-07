# PURPLE — Flipper-style multi-tool on STM32F411CEU6

A Flipper Zero inspired handheld multi-tool built on the WeAct "Purple" STM32F411CEU6
pill board, a 1.8" ST7735 TFT, 4 buttons, and add-on modules (SD card, IR, RF header).

## 1. Engine architecture

No RTOS in v1 — a small cooperative kernel keeps flash/RAM overhead tiny and is easier
to debug over SWD. An app is a C struct registered in a manifest; the kernel owns the
event loop and app lifecycle, exactly the mental model of Flipper's `ViewDispatcher`
but synchronous.

```
+-----------------------------------------------------------+
| apps/   menu  files  gpio  about  ...      (App registry) |
+-----------------------------------------------------------+
| engine/ kernel.c  app lifecycle, event loop, app stack    |
|         gui.c     1-bit framebuffer + 6x8 font + flush    |
|         menu.c    desktop / app launcher                  |
|         pluginvm.c runs .dfp script plugins from SD       |
+-----------------------------------------------------------+
| drivers/ st7735  spi  input  sd_spi  fat  uart  timer     |
+-----------------------------------------------------------+
| src/    startup.c  system.c (clock, systick)  main.c      |
+-----------------------------------------------------------+
```

### Event model

- `SysTick` fires every 1 ms: drives `delay_ms`, a tick counter, and button debounce.
- The input driver converts raw pin samples into `Event{type, button}`:
  `EV_PRESS`, `EV_RELEASE`, `EV_REPEAT` (auto-repeat after 500 ms, 100 ms rate).
- Events go into a small ring buffer; `kernel_run()` pops one per loop iteration and
  dispatches it to the active app's `on_event`, then flushes the GUI if the app
  marked the canvas dirty.

### App lifecycle

```c
typedef struct App {
    const char* name;
    void (*on_enter)(void);
    void (*on_event)(const Event* ev);
    void (*on_exit)(void);
} App;
```

- `kernel_start(app)` pushes the current app on a 3-deep stack and calls `on_enter`.
- `BACK` in an app calls `kernel_stop()` which pops and re-enters the one below.
- The bottom of the stack is `app_menu`, the desktop launcher.
- New built-in apps are one line in `apps_manifest.c` — the "plugin registry".

### File plugin execution (`.dfp` scripts)

v1 plugins are text scripts on the SD card, run by `engine/pluginvm.c` — this gives
user-extensible behavior without an ELF loader. Format: one command per line,
`#` comments, labels + `goto` for loops.

```
# blink.dfp
label top
backlight 1
delay 100
backlight 0
delay 400
goto top
```

Commands: `clear`, `text x y "str"`, `rect x y w h`, `line x1 y1 x2 y2`, `flush`,
`delay ms`, `gpio_write Pn v`, `gpio_read Pn` (stores in `$r`), `backlight 0|1`,
`led r g b` (when RGB module present), `beep hz ms`, `goto label`, `label name`,
`end`. The VM runs inside the Files app context so `BACK` aborts a running script.

### Roadmap to ELF plugins (.fap-style)

Phase 2 keeps the same app interface but loads ELF relocations from SD:
fixed 8 KB plugin slot, position-independent code, an exported-symbol table
(`gui_*`, `input_*`, `storage_*`) resolved at load time, validated magic + CRC.
The `App` struct is deliberately already the "app entry point" this needs.

## 2. Milestones

| Phase | Deliverable | Status |
|-------|-------------|--------|
| M1 | Boot: 48 MHz clock, ST7735 init, splash, 4-button navigation | this commit |
| M2 | Engine: kernel, GUI/framebuffer, menu, event system | this commit |
| M3 | SD card + minimal FAT16/FAT32 reader + file browser/viewer | this commit |
| M4 | `.dfp` plugin VM + example scripts on SD | this commit |
| M5 | GPIO/IR modules: DIO app, IR send app (TIM PWM) | next |
| M6 | Sub-GHz/NRF24 header + RF app | next |
| M7 | USB CDC CLI + live log; settings persistence (flash page) | next |
| M8 | ELF plugin loader (fap-style) | next |

## 3. Verification without hardware

- `make` cross-compiles with `arm-none-eabi-gcc -O2 -Wall -Wextra`; CI builds on
  every push and uploads the `.elf/.bin` artifacts.
- `tests/` runs the plugin VM parser and FAT path resolution on the host
  (plain gcc, no hardware needed).
- On hardware: flash `purple.bin` via DFU (`stm32flash`/`dfu-util` at 0x08000000)
  or ST-Link (`st-flash write purple.bin 0x8000000`).
