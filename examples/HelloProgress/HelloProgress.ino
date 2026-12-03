/**
 * @file HelloProgress.ino
 * @ingroup examples
 * @brief The smallest SmoothProgress sketch - start here
 *
 * Turn a potentiometer and watch a smooth progress bar follow it.
 *
 * Hardware:
 *   - 16x2 character LCD with an I2C backpack (PCF8574)
 *       LCD SDA -> A4, SCL -> A5, VCC -> 5V, GND -> GND   (Arduino Uno / Nano)
 *       (other boards: see the Wiring section of the README)
 *   - 10k potentiometer: outer pins to 5V and GND, middle pin to A0
 *     (no potentiometer? the bar will just show random noise from the floating pin)
 *
 * Libraries (Tools > Manage Libraries...):
 *   - "LiquidCrystal I2C" (by Frank de Brabander)
 *   - "SmoothProgress"
 *
 * Nothing on the screen? Turn the small blue contrast screw on the backpack,
 * and try address 0x3F instead of 0x27 below.
 */

#include <LiquidCrystal_I2C.h>   // 1. the LCD library FIRST
#include <SmoothProgress.h>      // 2. then SmoothProgress
#include <BarStyle1.h>           // 3. then a bar style (square frame)

LiquidCrystal_I2C lcd(0x27, 16, 2);   // I2C address 0x27, 16 columns, 2 rows

// Link the LCD to a bar style. All bars on this LCD will use this style.
LCD barDisplay(lcd, barStyle1);

// A bar 16 characters long, starting at column 0 of row 1 (the second row).
SmoothProgressBar bar(barDisplay, 16, 0, 1);

void setup()
{
    lcd.init();              // start the LCD first...
    lcd.backlight();
    barDisplay.begin();      // ...then load the bar characters into it
    lcd.clear();
}

void loop()
{
    int raw = analogRead(A0);                 // 0..1023
    int percent = map(raw, 0, 1023, 0, 100);  // 0..100

    lcd.setCursor(0, 0);                      // first row
    lcd.print(percent);
    lcd.print("%   ");                        // spaces erase old digits (e.g. "100" -> "9")

    bar.showProgressPct(percent);             // or: bar.showProgressRange(raw, 0, 1023);

    delay(50);
}
