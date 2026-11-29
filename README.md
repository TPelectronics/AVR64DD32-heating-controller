# History Log Integration — 2026

## What was added
- RAM ring buffer of the last 50 cycles (HIST_SIZE), newest at index 0
- HistPush():  called automatically on every State change (MeasureTick end)
- ViewLog():   setup menu entry 8 "Log view", UP/DOWN scroll, hold OK to exit
- Records: On-minutes, Off-minutes, State, day, hour:min, saving %

## Files changed
- LCD_meny.h : HIST block (unsigned int HistOn/Off/Save/Day), MAX_MENY_CHOICE 8, ViewLog proto
- Routine.c  : array definitions, HistCount=0, LastState=0xFF, MeasureTick hook:
               if (State != LastState) { HistPush(); LastState = State; }
- LCD_meny.c : HistPush() + ViewLog() at end of file; case 8 "Log view" in DisplayMeny()
- main.c     : case 8: ViewLog(); in setup switch
- routine.h  : extern CycleOnMin/CycleOffMin, extern LastState

## Design notes
- CycleOnMin/CycleOffMin are unsigned int: full range, NO 255 cap, NO casts
- HistSvPct = (CycleOffMin * 100UL) / (On+Off)  -> unsigned char %
- Push resets CycleOnMin/CycleOffMin for the next cycle

## Test plan (tomorrow)
1. Boot -> first record L00 appears automatically (LastState=0xFF trick)
2. OK -> menu -> "Log view" -> OK: browse with UP/DOWN, hold OK to exit
3. Trigger a state change -> verify new record L00, old ones shifted +1

---

# SSD1309 128x64 OLED (7-pin SPI) — ssd1309.c / ssd1309.h

Driver for the 128x64 OLED module with SSD1309 controller in 4-wire SPI mode,
written for the AVR64DD32 of this project (CodeVisionAVR, `#include <avr64dd32.h>`).

## Wiring (module pin -> AVR64DD32 pin)

| OLED module | AVR64DD32 | Function |
|---|---|---|
| GND | GND | |
| VCC (VDD) | 5V (or 3V3 if the module is marked 3.3 V-only) | module accepts 3.3-5 V |
| D0 / SCK / SCL | PA6 | SPI0 SCK (default routing, PORTMUX.SPIROUTEA=0) |
| D1 / SDA / DIN | PA4 | SPI0 MOSI |
| RES / RST | PC3 | reset (GPIO) |
| DC / D/C | PD2 | data/command (GPIO) |
| CS | PD1 | chip select (GPIO) |

The module has no MISO pin; PA5 (MISO) stays unused, PA7 is kept as SS output.
All pins are #defines at the top of `ssd1309.h` — change them there if you wired
different pins. SPI0 runs at F_CPU/4 in mode 0 (16 MHz -> 4 MHz SCK).

## Integration (2 lines in main.c)

```c
#include "ssd1309.h"
...
ssd1309_init();   // after ports_init() / clocks, anywhere before first draw
oled_demo();      // optional boot test pattern
```

## How graphics work

- The screen is a 1024-byte framebuffer `oled_fb` (128x64, 1 bit/pixel, page-major:
  each byte = 8 vertical pixels, LSB = top row of the page).
- Draw into the buffer with `oled_px / oled_hline / oled_vline / oled_line /
  oled_rect / oled_fillrect / oled_circle`, then call `ssd1309_flush()` to push
  all 8 pages (0xB0..0xB7 x 128 bytes) to the panel.
- Bitmaps: 1-bit images as `flash unsigned char img[] = {...}` in XBM layout
  (MSB = leftmost pixel, rows padded to whole bytes), drawn with
  `oled_bmp(x, y, w, h, img)`. Convert PNG/BMP with the LCD Vision editor that
  ships with CodeVisionAVR, or any image-to-XBM/C-array tool.
- Text/fonts: easiest with CodeVisionAVR's built-in SSD1309 glcd library
  (`#include <glcd.h>`, `glcd_init/glcd_clear/glcd_textxy/glcd_line/...`,
  configure the display in Project|Configure / CodeWizardAVR) — see
  http://www.hpinfotech.ro/cvavr-graphic-lib.html (User Manual ch. 5.12).
- Extra commands via `ssd1309_cmd()`: contrast `0x81 <val>`, invert `0xA7`,
  normal `0xA6`, display off (sleep) `0xAE`, on `0xAF`.

## Troubleshooting

- **Completely dark**: check VCC (3.3-5 V) and GND, confirm the RES pulse in
  `ssd1309_init()`, and that the charge-pump command `0x8D 0x14` is sent.
  Raise contrast with `ssd1309_cmd(0x81); ssd1309_cmd(0xFF);`.
- **Garbage / noise**: verify the wiring matches the #defines in `ssd1309.h`
  (SCK=PA6, MOSI=PA4, CS=PD1, DC=PD2, RES=PC3). On AVR64DD32, SPI0 defaults to
  PA4-PA7; do not change PORTMUX.SPIROUTEA unless you move the OLED pins too.
  This project is AVR64DD32 — do not use the AVR128DB64 header/pinout here.
- **Mirrored horizontally**: use segment remap `0xA0` instead of `0xA1`.
  **Flipped vertically**: use COM scan `0xC0` instead of `0xC8`.
