#ifndef BAR_STYLE_1
#define BAR_STYLE_1

// Contains the bit masks defining a style for a smooth progress bar 
// to be used with SmoothProgress library
// https://github.com/Gjorgjevikj/SmoothProgress.git
// 
// smooth progress bar in square frame
// 1 pixel frame, 1 pixel margin to frame, square edges

#include "barstyle.h"

// Usage:  LCD barDisplay(lcd, barStyle1);
// To keep this style in FLASH (saves 49 bytes of RAM): put  #define BAR_STYLE_1_IN_PROGMEM  (this style only)
// or  #define BAR_STYLES_IN_PROGMEM  (all styles) BEFORE including this header, and wrap it:
//          LCD barDisplay(lcd, inPROGMEM(barStyle1));

#if (defined BAR_STYLE_1_IN_PROGMEM) || (defined BAR_STYLES_IN_PROGMEM)
static const PROGMEM struct barstyle
#else
static const struct barstyle
#endif

barStyle1 = {
    {
        { // leftANDmask  
            0b00000,
            0b00000,
            0b00111,
            0b00111,
            0b00111,
            0b00111,
            0b00000,
            0b00000},
        { // leftORmask  
            0b11111,
            0b10000,
            0b10000,
            0b10000,
            0b10000,
            0b10000,
            0b10000,
            0b11111}
    },
    {
        { // rightANDmask
            0b00000,
            0b00000,
            0b11100,
            0b11100,
            0b11100,
            0b11100,
            0b00000,
            0b00000},
        { // rightORmask
            0b11111,
            0b00001,
            0b00001,
            0b00001,
            0b00001,
            0b00001,
            0b00001,
            0b11111}
    },
    {
        { // middleANDmask
            0b00000,
            0b00000,
            0b11111,
            0b11111,
            0b11111,
            0b11111,
            0b00000,
            0b00000},
        { // middleORmask
            0b11111,
            0b00000,
            0b00000,
            0b00000,
            0b00000,
            0b00000,
            0b00000,
            0b11111}
    },
    2, // LeftOffset
    2, // RightOffset
    0 // direction...
};


#endif // BAR_STYLE_1
