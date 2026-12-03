#ifndef BAR_STYLE_4
#define BAR_STYLE_4

// Contains the bit masks defining a style for a smooth progress bar 
// to be used with SmoothProgress library
// https://github.com/Gjorgjevikj/SmoothProgress.git
// 
// Defines a smooth horizontal progress bar in a rounded frame
// 1 pixel rounded frame, 1 pixel margin to the frame

#include "barstyle.h"

// Usage:  LCD barDisplay(lcd, barStyle4);
// To keep this style in FLASH (saves 49 bytes of RAM): put  #define BAR_STYLE_4_IN_PROGMEM  (this style only)
// or  #define BAR_STYLES_IN_PROGMEM  (all styles) BEFORE including this header, and wrap it:
//          LCD barDisplay(lcd, inPROGMEM(barStyle4));

#if (defined BAR_STYLE_4_IN_PROGMEM) || (defined BAR_STYLES_IN_PROGMEM)
static const PROGMEM struct barstyle
#else
static const struct barstyle
#endif

barStyle4 = {
    {
        { // leftANDmask
            0b00000,
            0b00000,
            0b00011,
            0b00111,
            0b00111,
            0b00011,
            0b00000,
            0b00000},
        { // leftORmask
            0b00111,
            0b01000,
            0b10000,
            0b10000,
            0b10000,
            0b10000,
            0b01000,
            0b00111}
    },
    {
        { // rightANDmask
            0b00000,
            0b00000,
            0b11000,
            0b11100,
            0b11100,
            0b11000,
            0b00000,
            0b00000},
        { // rightORmask
            0b11100,
            0b00010,
            0b00001,
            0b00001,
            0b00001,
            0b00001,
            0b00010,
            0b11100}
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
    2, // left offset, 
    2, // right offset
    0  // orientation
};

#endif // !BAR_STYLE_4
