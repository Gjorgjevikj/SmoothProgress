#ifndef BAR_STYLE_DIAL_V
#define BAR_STYLE_DIAL_V

// Contains the bit masks defining a style for a smooth progress bar
// to be used with SmoothProgress library
// https://github.com/Gjorgjevikj/SmoothProgress.git
//
// vertical dial for DialBar: an arrow pointing at a dotted scale on the left, moving upwards
// The pointer is the middle AND mask; the scale is the begin (bottom) / blank middle / end (top) characters.

#include "barstyle.h"

// Usage:  LCD barDisplay(lcd, barStyleDialV);   SmoothDialBar dial(barDisplay, 4, 0, 3);
// To keep this style in FLASH: put  #define BAR_STYLE_DIAL_V_IN_PROGMEM  (this style only)
// or  #define BAR_STYLES_IN_PROGMEM  (all styles) BEFORE including this header, and wrap it:
//          LCD barDisplay(lcd, inPROGMEM(barStyleDialV));

#if (defined BAR_STYLE_DIAL_V_IN_PROGMEM) || (defined BAR_STYLES_IN_PROGMEM)
static const PROGMEM struct barstyle
#else
static const struct barstyle
#endif

barStyleDialV = {
    {
        { // startANDmask (empty: the begin character is the frame only)
            0b00000,
            0b00000,
            0b00000,
            0b00000,
            0b00000,
            0b00000,
            0b00000,
            0b00000},
        { // startORmask (bottom character)
            0b00000,
            0b10000,
            0b00000,
            0b10000,
            0b00000,
            0b10000,
            0b00000,
            0b11000}
    },
    {
        { // endANDmask (not used by a dial)
            0b00000,
            0b00000,
            0b00000,
            0b00000,
            0b00000,
            0b00000,
            0b00000,
            0b00000},
        { // endORmask (top character)
            0b11000,
            0b00000,
            0b10000,
            0b00000,
            0b10000,
            0b00000,
            0b10000,
            0b00000}
    },
    {
        { // middleANDmask: the dial pointer
            0b00000,
            0b00000,
            0b00100,
            0b01111,
            0b00100,
            0b00000,
            0b00000,
            0b00000},
        { // middleORmask: the scale
            0b00000,
            0b10000,
            0b00000,
            0b10000,
            0b00000,
            0b10000,
            0b00000,
            0b10000}
    },
    0, // start offset
    0, // end offset
    1  // direction: vertical
};

#endif // BAR_STYLE_DIAL_V
