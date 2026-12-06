/**
 * @file StylesInFlash.ino
 * @ingroup examples
 * @brief Demonstrates how to save memory by storing the styles in the flash memory
 *
 * This example shows how to save memory by storing the styles in the flash memory 
 * and use the styles stored in flash memory (instead of SRAM)
 */

// Wiring
// For serial (I2C) wiring follow the recommendations for your adapter board
// or for the most common boards you can find a guide at the Wiring section of the README: https://github.com/Gjorgjevikj/SmoothProgress#wiring

//First include the Liquid Crystal library <LiquidCrystal_I2C.h>  
#include <LiquidCrystal_I2C.h> 

// then include the Smooth progress bars library
#define SMOOTH_PROGRESS_OPTIMIZED_DISPLAY
//#define SMOOTH_PROGRESS_GAP 1
#include <SmoothProgress.h>

// SmoothProgress supports different styles, each stored in separate .h file that should be included next
// Let's include the style for horizontal progress bar as in a rounded frame with 1 pixel margin
// To use the program (flash) memory (A.K.A. PROGMEM) for storing the masks that define the style of the progress bar (and save some RAM memory)
// insert #define BAR_STYLE_<name>_IN_PROGMEM (one style, the exact name is in the style header) or #define BAR_STYLES_IN_PROGMEM (all styles) before including the style header(s)
// do not forget to use the wrapper when passing the style structure to barstyle constructor
#define BAR_STYLES_IN_PROGMEM
#include <BarStyle4.h>

// Define the lcd object for the display as usual
LiquidCrystal_I2C lcd(0x27, 16, 2);  // set the LCD address to 0x27 for a 16 chars and 2 line display

// The library supports multiple progress bars (up to 4) on a single display, different styles and multiple displays 
// but the hardware limitation of these displays dictates that all progress bars on a single display have to share the same style
// Create the association between the lcd display and the progress bar style 
// as a bar_display (LCD) object dispA to be used when creating the smooth progress bar object
// If the style is stored in PROGMEM use the inPROGMEM wrapper !!!
LCD dispA(lcd, inPROGMEM(barStyle4));

// Create the object representing the smooth progress bar 
SmoothProgressBar spb1(dispA, 10, 0, 0, 0); // progress bar 10 characters wide, at 0-th row, 0-th column, as progress bar 0
SmoothProgressBar spb2(dispA, 12, 0, 1, 1); // progress bar 12 characters wide, at 1-th row, 0-th column, as progress bar 1

// you can define your own style 
static const PROGMEM struct barstyle
// or use 
// static const struct barstyle
// to store it in SRAM
myBarStyle = { 
    {
        { // startANDmask - fill area (left)
            0b00000,  // .....
            0b00000,  // .....
            0b00001,  // ....#
            0b00101,  // ..#.#
            0b00101,  // ..#.#
            0b00001,  // ....#
            0b00000,  // .....
            0b00000   // .....
        },
        { // startORmask - frame (left)
            0b00111,  // ..###
            0b01000,  // .#...
            0b10000,  // #....
            0b10000,  // #....
            0b10000,  // #....
            0b10000,  // #....
            0b01000,  // .#...
            0b00111   // ..###
        }
    },
    {
        { // endANDmask - fill area (right)
            0b00000,  // .....
            0b00000,  // .....
            0b10000,  // #....
            0b10100,  // #.#..
            0b10100,  // #.#..
            0b10000,  // #....
            0b00000,  // .....
            0b00000   // .....
        },
        { // endORmask - frame (right)
            0b11100,  // ###..
            0b00010,  // ...#.
            0b00001,  // ....#
            0b00001,  // ....#
            0b00001,  // ....#
            0b00001,  // ....#
            0b00010,  // ...#.
            0b11100   // ###..
        }
    },
    {
        { // middleANDmask - fill area (middle)
            0b00000,  // .....
            0b00000,  // .....
            0b10101,  // #.#.#
            0b10101,  // #.#.#
            0b10101,  // #.#.#
            0b10101,  // #.#.#
            0b00000,  // .....
            0b00000   // .....
        },
        { // middleORmask - frame (middle)
            0b11111,  // #####
            0b00000,  // .....
            0b00000,  // .....
            0b00000,  // .....
            0b00000,  // .....
            0b00000,  // .....
            0b00000,  // .....
            0b11111   // #####
        }
    },
    2, // startOffset: unfillable pixels at the left
    2, // endOffset: unfillable pixels at the right
    0  // orientation: 0 = horizontal, 1 = vertical
};
void setup()
{
    // do the usual lcd initialization for the used liquid crystal library
    lcd.init();   

    lcd.backlight();              
    lcd.print("Smooth progress bar");

    // also initialize the bar_display object (loads the style)
    dispA.begin();

    delay(2000);
    lcd.clear();


    int pbs = spb1.size();
    for(int i = 0; i<=pbs; i++)
    {
        spb1.showProgress(i);
        delay(500);
    }
    delay(500);
    lcd.clear();
}

int b1 = 0, b2 = 0;
int d1ch1 = 4;
int d2ch1 = 1;
int change = 1;
int cc=0;
char buffer[16];

void loop()
{
    sprintf(buffer, "%3d%%", b1);
    lcd.setCursor(12, 0);                      // move cursor to top left
    lcd.print(buffer);                         // print the string on the display
    sprintf(buffer, "%3d%%", b2%100);
    lcd.setCursor(12, 1);                      // move cursor to top left
    lcd.print(buffer);                         // print the string on the display
    cc++;

    spb1.showProgressPct(b1+6*sin(b1/5));
    spb2.showProgressPct(b2%100+10*cos(b2/3));
    
    if (b1 <= 100 && b1+d1ch1 > 100)
    {
        d1ch1=-d1ch1;
    }
    if( b1 >=0 && b1+d1ch1 < 0)
    {
        d1ch1=-d1ch1;
    }
    
    b1+=d1ch1;
    b2+=d2ch1;

    if (b2 > 100)
        b2 = 0;
    if (b2 < 0)
        b2 = 100;

    delay(100);
    if(cc%100==0)
    {
        // you can change the style while the progress bars are running
        if (&dispA.getStyle() == &barStyle4)
            dispA.setStyle(inPROGMEM(myBarStyle));
        else
            dispA.setStyle(inPROGMEM(barStyle4));

    }
}
