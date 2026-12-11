# SmoothProgress

![SmoothProgress LCD Graph](extras/SmoothProgressLogoS.png)

Smooth, pixel-by-pixel progress bars for character LCD displays (16x2, 20x4, ...) on Arduino.

A normal character LCD can only show whole characters, so a plain progress bar jumps in steps of one character. SmoothProgress uses the display's custom characters so the bar grows **one pixel column at a time** (one pixel row for vertical bars).

- Horizontal and vertical bars
- Up to 4 independent bars per display
- 14 ready-made styles (frames, rounded ends, battery, thermometer, signal strength), or design your own
- Works with `LiquidCrystal`, `LiquidCrystal_I2C`, `hd44780` and most other HD44780 LCD libraries
- Works with several displays at once, each with its own style

![ProgressBar1](extras/spb2s1.png) ![ProgressBar4](extras/spb2s4.png) ![ProgressBat](extras/BatteryGauge_6.jpg)

## Contents
- [Installation](#installation)
- [Wiring](#wiring)
- [Quick start](#quick-start)
- [How it works](#how-it-works)
- [Choosing a style](#choosing-a-style)
- [API summary](#api-summary)
- [Faster updates: optimized display](#faster-updates-optimized-display)
- [Dials: a moving pointer](#dials-a-moving-pointer)
- [The gaps between characters](#the-gaps-between-characters)
- [Saving RAM: styles in flash](#saving-ram-styles-in-flash)
- [Troubleshooting](#troubleshooting)
- [Examples](#examples)
- [Limitations](#limitations)

## Installation

1. In the Arduino IDE open **Tools → Manage Libraries...**, search for **SmoothProgress** and click **Install**.
2. Also install a library for your LCD (SmoothProgress draws through it):
   - LCD with a small **I2C backpack** board on the back (4 wires): install **LiquidCrystal I2C** (by Frank de Brabander).
   - LCD wired **directly** (6+ wires): use **LiquidCrystal**, which comes with the Arduino IDE.

Manual installation: copy this folder into `Documents/Arduino/libraries/` and restart the IDE.

## Wiring

SmoothProgress has no wiring of its own. Connect the LCD the way your LCD library expects.

**I2C backpack** (most common):

| LCD backpack | Uno / Nano | Mega | ESP8266 (NodeMCU) | ESP32 | Raspberry Pi Pico |
|---|---|---|---|---|---|
| SDA | A4 | 20 | D2 (GPIO4) | GPIO21 | GP4 (pin 6) |
| SCL | A5 | 21 | D1 (GPIO5) | GPIO22 | GP5 (pin 7) |
| VCC | 5V | 5V | see note | see note | VBUS (pin 40), see note |
| GND | GND | GND | GND | GND | GND |

The usual I2C address is `0x27`, sometimes `0x3F`.

> **3.3 V boards (ESP8266, ESP32, Raspberry Pi Pico):** most 1602/2004 LCDs are 5 V parts. Power them from 5 V and use a level shifter on SDA/SCL, or buy a 3.3 V LCD.

**Direct (parallel, 4-bit) wiring**, as used in the `BasicProgress` example: RS→12, E→11, D4→5, D5→4, D6→3, D7→2, RW→GND, a 10 kΩ potentiometer on V0 for contrast, and a 220 Ω resistor for the backlight. See the [Arduino LCD guide](https://docs.arduino.cc/learn/electronics/lcd-displays).

## Quick start

This complete sketch (`File → Examples → SmoothProgress → HelloProgress`) shows a bar that follows a potentiometer on A0:

```cpp
#include <LiquidCrystal_I2C.h>   // 1. the LCD library FIRST
#include <SmoothProgress.h>      // 2. then SmoothProgress
#include <BarStyle1.h>           // 3. then a bar style (square frame)

LiquidCrystal_I2C lcd(0x27, 16, 2);              // address 0x27, 16 columns, 2 rows

LCD barDisplay(lcd, barStyle1);                  // link the LCD to a style
SmoothProgressBar bar(barDisplay, 16, 0, 1);     // 16 chars long, column 0, row 1

void setup() {
  lcd.init();               // start the LCD first...
  lcd.backlight();
  barDisplay.begin();       // ...then load the bar characters into it
  lcd.clear();
}

void loop() {
  int percent = map(analogRead(A0), 0, 1023, 0, 100);

  lcd.setCursor(0, 0);
  lcd.print(percent);
  lcd.print("%   ");

  bar.showProgressPct(percent);   // 0..100
  delay(50);
}
```

Using the built-in `LiquidCrystal` (parallel wiring) instead? Change only the LCD lines:

```cpp
#include <LiquidCrystal.h>
...
LiquidCrystal lcd(12, 11, 5, 4, 3, 2);   // rs, en, d4, d5, d6, d7
...
lcd.begin(16, 2);                        // instead of lcd.init() / lcd.backlight()
```

**Three rules to remember:**
1. Include order: **LCD library → `SmoothProgress.h` → `BarStyleXX.h`**.
2. In `setup()`: start the LCD **first** (`lcd.init()` or `lcd.begin(16, 2)`), **then** call `barDisplay.begin()`.
3. Every bar on one display needs its own **id** (0..3).

## How it works

```
SmoothProgressBar bar(barDisplay, length, col, row, id);
                       │          │       │    │    └ 0..3, different for every bar on this LCD (default 0)
                       │          │       │    └ row of the first character (0 = top row)
                       │          │       └ column of the first character (0 = leftmost)
                       │          └ length in characters (2..40)
                       └ an LCD object: your LCD + a style
```

- `col, row` use the same order as `lcd.setCursor(col, row)`. For a **vertical** bar, `row` is the **bottom** character and the bar grows upwards, so `row` must be at least `length - 1`.
- `LCD` (also available as `SmoothProgressDisplay`) ties one LCD to one style. A display has only **8 custom characters**: 4 are shared by all bars and 1 belongs to each bar. That is why the limit is 4 bars per display, all in the same style.
- Every bar is drawn as `[begin][full][full][partial][blank][blank][end]`. Only the *partial* character changes shape as the bar grows.

## Choosing a style

Include one header and pass its variable to `LCD`:

| Header | Variable | Look | Direction |
|---|---|---|---|
| `BarStyle0.h` | `barStyle0` | plain block, no frame | horizontal |
| `BarStyle1.h` | `barStyle1` | square frame, 1 px margin | horizontal |
| `BarStyle2.h` | `barStyle2` | plain, rounded ends, no frame | horizontal |
| `BarStyle3.h` | `barStyle3` | rounded frame, no margin | horizontal |
| `BarStyle4.h` | `barStyle4` | rounded frame, 1 px margin | horizontal |
| `BarStyleBAT.h` | `barStyleBat` | battery | horizontal |
| `BarStyleBat0.h` | `barStyleBat0` | battery (variant) | horizontal |
| `BarStyleBat1.h` | `barStyleBat1` | battery (variant) | horizontal |
| `BarStyleSS.h` | `barStyleSS` | signal strength (use length 3) | horizontal |
| `BarStyleV0.h` | `barStyleV0` | plain block, no frame | vertical |
| `BarStyleV1.h` | `barStyleV1` | square frame, 1 px margin | vertical |
| `BarStyleV2.h` | `barStyleV2` | frame with rounded ends | vertical |
| `BarStyleBatV.h` | `barStyleBatV` | battery | vertical |
| `BarStyleVT.h` | `barStyleVT` | thermometer | vertical |

You can switch the style at runtime with `barDisplay.setStyle(barStyle2);`. Every bar on that display changes on its next update.

### Designing your own style

The easiest way is the **bar style editor**, [`extras/BarStyleEditor.html`](extras/BarStyleEditor.html). It is a single HTML file that works offline: download it (or open it from the library's `extras` folder) and open it in any web browser. 

![BarStyleEditor](extras/BarStyleEditor.png)

You can:

- start from any built-in style or import an existing style header;
- draw the start, middle and end characters pixel by pixel (pencil, eraser, fill, flip and shift);
- preview the bar live, with animation, on character LCDs from 8x1 to 40x4 (optionally counting the gaps between characters, as with `SMOOTH_PROGRESS_GAP 1`);
- design dials on the **Dial** tab: the pointer, the scale and the begin/end characters, previewed as `SmoothDialBar` draws them;
- copy the style as a C array or download it as a ready-to-use `BarStyleXX.h` file.

For the details of the data format, see the `barstyle` structure in [`src/barstyle.h`](src/barstyle.h) (it has an annotated example) and the `myBarStyle` definition in the `StylesInFlash` example.

## API summary

| Call | What it does |
|---|---|
| `LCD barDisplay(lcd, barStyle1);` | Link an LCD to a style |
| `barDisplay.begin();` | Load the bar characters. Call it in `setup()` after the LCD has started |
| `barDisplay.setStyle(barStyle2);` | Change the style of all bars on this LCD |
| `SmoothProgressBar bar(barDisplay, length, col, row, id);` | Create a bar (`id` defaults to 0) |
| `bar.showProgressPct(p);` | Draw the bar at `p` percent (0..100) |
| `bar.showProgressRange(v, min, max);` | Draw any value, e.g. `bar.showProgressRange(analogRead(A0), 0, 1023)` |
| `bar.showProgress(px);` | Draw the bar with `px` pixels filled (0..`bar.size()`) |
| `bar.size()` | Number of pixels the bar can show |
| `bar.setPosition(col, row);` / `bar.setLength(n);` | Move or resize the bar (clear the old place yourself) |
| `bar.invalidate();` | With `SMOOTH_PROGRESS_OPTIMIZED_DISPLAY`: redraw the whole bar next time (after `lcd.clear()` or text printed over it) |

Values outside the valid range are clamped, so `showProgressPct(120)` draws a full bar.

Full reference: [gjorgjevikj.github.io/SmoothProgress](https://gjorgjevikj.github.io/SmoothProgress/) and the comments in [`src/SmoothProgress.h`](src/SmoothProgress.h).

## Faster updates: optimized display

By default, every `showProgress...` call sends **all** characters of the bar to the LCD. Define `SMOOTH_PROGRESS_OPTIMIZED_DISPLAY` and each bar remembers what it shows, so a call sends **only the characters that changed** (usually 1 or 2), and nothing at all when the value is the same:

```cpp
#define SMOOTH_PROGRESS_OPTIMIZED_DISPLAY   // BEFORE including SmoothProgress.h
#include <LiquidCrystal_I2C.h>
#include <SmoothProgress.h>
```

| | Default | Optimized |
|---|---|---|
| Bytes sent per update, 16-character bar | ~26 | ~9 |
| Bytes sent per update, 40-character bar | ~50 | ~9 |
| Bytes sent when the value did not change | ~26 to 50 | 0 |
| Extra RAM | none | 1 byte per bar on AVR (none on 32-bit boards, where it fits in padding) |
| Extra flash (Uno) | none | from about 120 bytes less to 70 bytes more, depending on the sketch (slightly less on ESP32 and STM32) |

The saving is for bars that stay in place: after `setPosition()` or `setLength()` the next update redraws the whole bar. If anything else writes over the bar on the screen, such as `lcd.clear()` or `lcd.print()`, call `bar.invalidate()` so that the next update redraws it completely:

```cpp
lcd.clear();
bar.invalidate();          // the screen no longer shows the bar
bar.showProgressPct(p);    // draws the whole bar again
```

After `barDisplay.setStyle(...)`, the shared characters change on the screen immediately, and each bar's growing edge (its partial character) changes on its next value change. Call `bar.invalidate()` as well if the bar may be shown again at the **same** value, or when switching between a horizontal and a vertical style.

`invalidate()` also compiles (and does nothing) without the define, so a sketch can switch the option on and off freely.

## Dials: a moving pointer

`SmoothDialBar` draws a pointer gliding along a scale, like the tuning dial of an old radio, instead of a filling bar. It has the same constructor and `showProgress` / `showProgressPct` / `showProgressRange` methods as `SmoothProgressBar`:

```cpp
#include <BarStyleDial.h>                          // T-shaped pointer over a dotted scale
LCD barDisplay(lcd, barStyleDial);
SmoothDialBar dial(barDisplay, 16, 0, 1);          // length 16, column 0, row 1, id 0
dial.showProgressRange(frequency, 880, 1080);      // pointer position for 88.0 .. 108.0 MHz
```

```
[begin][blank][blank][left part][right part][blank][blank][end]
```

- The **pointer** is the style's middle AND mask (one character at most, 5x8 pixels); the **scale** is the begin, blank middle and end characters. The pointer moves one pixel at a time, so it is usually split over two characters.
- A dial uses **two** CGRAM slots, 4+id and 5+id: use id 0..2, and do not give the next id to another bar on the same display (a dial with id 0 and a progress bar with id 2 is fine).
- Vertical styles (`BarStyleDialV.h`) move the pointer upwards from the bottom character.
- Works with `SMOOTH_PROGRESS_OPTIMIZED_DISPLAY`: a move sends only the pointer's 1 or 2 characters, plus the ones it left.

To make the pointer move at an even speed across character borders, see [the gaps between characters](#the-gaps-between-characters). See [examples/DialBar](examples/DialBar/DialBar.ino).

## The gaps between characters

On a real LCD there is a gap of about one pixel between neighbouring characters, where nothing can be drawn. By default the library ignores it: a bar fills the last pixel column of one character and then, on the next step, the first column of the next one, so the motion jumps a little at every character border. Define `SMOOTH_PROGRESS_GAP 1` to count the gap as one pixel position that is never visible, for both progress bars and dials:

```cpp
#define SMOOTH_PROGRESS_GAP 1          // BEFORE including SmoothProgress.h
```

Progress bar, two middle characters, one step per picture:

```
SMOOTH_PROGRESS_GAP 0 (default): 5 steps per character
#....|.....  ##...|.....  ###..|.....  ####.|.....  #####|.....  #####|#....
SMOOTH_PROGRESS_GAP 1: 6 steps per character, the 6th fills the (invisible) gap
#....|.....  ##...|.....  ###..|.....  ####.|.....  #####|.....  #####|.....  #####|#....
```

Dial pointer moving from one character to the next:

```
SMOOTH_PROGRESS_GAP 0 (default):
#####|.....  .####|#....  ..###|##...  ...##|###..  ....#|####.  .....|#####
SMOOTH_PROGRESS_GAP 1: one pixel column of the pointer hides in the gap
#####|.....  .####|.....  ..###|#....  ...##|##...  ....#|###..  .....|####.  .....|#####
```

The values passed to `showProgress()` then count the gaps too, so `size()` grows by one per gap: a horizontal progress bar has length*6-1 positions instead of length*5 (minus the style's offsets), a dial (length-1)*6 instead of (length-1)*5; vertically 9 instead of 8 per character. `showProgressPct()` and `showProgressRange()` scale automatically. On a progress bar, a value that falls in a gap shows the same picture as the value before it, so with `SMOOTH_PROGRESS_OPTIMIZED_DISPLAY` nothing is sent for it.

## Saving RAM: styles in flash

Each style uses 49 bytes of RAM. On an Uno (2 KB RAM) you can keep styles in flash instead:

```cpp
#define BAR_STYLES_IN_PROGMEM          // BEFORE including the style headers
#include <BarStyle1.h>

LCD barDisplay(lcd, inPROGMEM(barStyle1));      // wrap the style with inPROGMEM(...)
barDisplay.setStyle(inPROGMEM(barStyle1));       // also when changing styles
```

> ⚠️ If a style is in flash but you forget `inPROGMEM(...)`, the sketch still compiles, but the bar shows garbage.

## Troubleshooting

| Problem | Cause / fix |
|---|---|
| `#error "No supported LiquidCrystal library included..."` | Include the LCD library **before** `SmoothProgress.h`. If *Sketch → Include Library* added extra headers, keep only `SmoothProgress.h` plus the style(s) you use. |
| Screen lights up but shows nothing, or only a row of blocks | Turn the contrast potentiometer (on the I2C backpack it is the small blue screw). For I2C, try address `0x3F` instead of `0x27`, or run an I2C scanner sketch. |
| Bar shows random garbage | The style is in flash (`BAR_STYLES_IN_PROGMEM`) but was passed without `inPROGMEM(...)`. |
| Bar does not appear, or text corrupts the bar | Call `barDisplay.begin()` **after** `lcd.init()` / `lcd.begin()`, and always `lcd.setCursor()` before printing. |
| Two bars flicker or copy each other | Give every bar on the same LCD a different id (last constructor argument: 0, 1, 2, 3). |
| Your own `lcd.createChar` characters disappear | The bars use custom characters 0..3 plus 4+id. With only bar 0, characters 5, 6 and 7 are free (see the `SinglePBudc` example). Libraries such as BigNumbers or LCDGraph also use them and will clash. |
| A vertical bar is drawn in the wrong place | `row` is the **bottom** of a vertical bar. It must be at least `length - 1`. |
| Display flickers or the sketch is slow | Each call redraws the whole bar. Only call `showProgress...` when the value changes, or use the [optimized display](#faster-updates-optimized-display) option. |
| With `SMOOTH_PROGRESS_OPTIMIZED_DISPLAY`, parts of the bar are missing after `lcd.clear()`, or its edge keeps the old style after `setStyle()` | Call `bar.invalidate()` after clearing or printing over the bar, and after changing the style. |
| Old number digits stay on screen (`100%` then `99%%`) | Print a few spaces after the number, or use `sprintf(buf, "%3d%%", p)`. |
| Compile error about `LCD` being defined twice | Another library (e.g. New LiquidCrystal) also defines `LCD`. Put `#define SMOOTH_PROGRESS_NO_LEGACY_NAMES` before `#include <SmoothProgress.h>` and use `SmoothProgressDisplay` instead of `LCD`. |

## Examples

In the IDE: **File → Examples → SmoothProgress**. Each one can also be tried in the Wokwi online simulator without hardware.

| Example | Level | What it shows |
|---|---|---|
| [HelloProgress](https://wokwi.com/projects/483066567999396865) | ⭐ start here | One bar following a potentiometer, I2C LCD |
| [BasicProgress](https://wokwi.com/projects/340163942547456594) | ⭐ | One bar on a directly wired LCD; moving and resizing a bar |
| [TwoPB_i2c](https://wokwi.com/projects/340162617844695634) | ⭐ | Two bars and switching styles |
| [FourPB](https://wokwi.com/projects/340163248599859794) | ⭐⭐ | The maximum: four bars on one display |
| [VerticalProgressBar](https://wokwi.com/projects/340162249626747475) | ⭐⭐ | Two vertical bars on a 20x4 LCD |
| [VerticalProgressBarTemp](https://wokwi.com/projects/340162445985186388) | ⭐⭐ | Four vertical thermometer gauges |
| [BatteryGauge](https://wokwi.com/projects/340161967281930834) | ⭐⭐ | Horizontal and vertical battery gauges |
| [SinglePBudc](https://wokwi.com/projects/340163109423415890) | ⭐⭐ | Using the free custom characters next to a bar |
| [StylesInFlash](https://wokwi.com/projects/340162932171080276) | ⭐⭐⭐ | Styles in flash memory and a custom style |
| [MultipleDisplays](https://wokwi.com/projects/340166928469328468) | ⭐⭐⭐ | Three LCDs at once with the hd44780 library |
| [DialBar](https://wokwi.com/projects/483066139767221249) | ⭐⭐ | A radio tuning dial: a pointer gliding along a scale |

### More screenshots

![ProgressBar0](extras/spb2s0.png) ![ProgressBar2](extras/spb2s2.png) ![ProgressBar3](extras/spb2s3.png) ![DialBar](extras/DialBar.png)

![ProgressV2](extras/v2.png) ![ProgressT4v](extras/T4v.png) ![ProgressBat4h](extras/Bat4h.png) ![ProgressBat4v](extras/Bat4v.png)

## Limitations

- At most 4 independent bars per display (the LCD has only 8 custom characters); a dial counts as two.
- All bars on one display share the same style.
- By default every update redraws the whole bar, which is slow on these displays, so update only on change (or use the [optimized display](#faster-updates-optimized-display) option).
- Conflicts with other libraries that use the custom characters (e.g. [BigNumbers](https://github.com/seanauff/BigNumbers), [LCDGraph](https://github.com/jgOhYeah/LCDGraph)).

Ideas for the future: slider mode.

## License

GPL-3.0. See [LICENSE](LICENSE).
