/**
 * @file DialBar.ino
 * @ingroup examples
 * @brief A radio tuning dial: a pointer gliding along a scale, one pixel at a time
 *
 * Turn the potentiometer to "tune" between 88.0 and 108.0 MHz; with no potentiometer the
 * dial sweeps back and forth by itself.
 *
 * The pointer is usually split over two neighbouring characters. With
 *     #define SMOOTH_PROGRESS_DIAL_GAP 1
 * the pointer also moves through the thin gap between the characters of the LCD (its pixels are
 * invisible there), so its speed looks even across character borders. Try both.
 *
 * Hardware:
 *   - 16x2 character LCD with an I2C backpack (PCF8574)
 *       LCD SDA -> A4, SCL -> A5, VCC -> 5V, GND -> GND   (Arduino Uno / Nano)
 *   - optional: 10k potentiometer, middle pin to A0 (then set USE_POT to 1)
 *
 * Libraries: "LiquidCrystal I2C" (by Frank de Brabander), "SmoothProgress"
 */

#define SMOOTH_PROGRESS_DIAL_GAP 0            // 0: ignore the gaps between characters
#define SMOOTH_PROGRESS_OPTIMIZED_DISPLAY     // send only what changed (optional)
#define USE_POT 0                             // 1: tune with a potentiometer on A0

#include <LiquidCrystal_I2C.h>
#include <SmoothProgress.h>
#include <BarStyleDial.h>                     // T-shaped pointer over a dotted scale

LiquidCrystal_I2C lcd(0x27, 16, 2);
LCD barDisplay(lcd, barStyleDial);

// A dial 16 characters long on row 1. It uses CGRAM slots 4 and 5 (id 0 and the next one).
SmoothDialBar dial(barDisplay, 16, 0, 1);

void setup()
{
    lcd.init();
    lcd.backlight();
    barDisplay.begin();
    lcd.clear();
}

void showFrequency(int f) // f in 0.1 MHz, e.g. 1043 = 104.3 MHz
{
    lcd.setCursor(0, 0);
    lcd.print("FM ");
    if (f < 1000) lcd.print(' ');
    lcd.print(f / 10);
    lcd.print('.');
    lcd.print(f % 10);
    lcd.print(" MHz");
}

void loop()
{
#if USE_POT
    int f = map(analogRead(A0), 0, 1023, 880, 1080);
#else
    static int f = 880, df = 1;
    f += df;
    if (f >= 1080 || f <= 880) df = -df;     // sweep back and forth
#endif
    showFrequency(f);
    dial.showProgressRange(f, 880, 1080);    // the whole scale is 88.0 .. 108.0 MHz
    delay(60);
}
