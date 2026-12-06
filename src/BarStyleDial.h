#ifndef BAR_STYLE_DIAL
#define BAR_STYLE_DIAL

// Contains the bit masks defining a style for a smooth progress bar
// to be used with SmoothProgress library
// https://github.com/Gjorgjevikj/SmoothProgress.git
//
// dial (radio tuning scale) for DialBar: a T-shaped pointer over a dotted scale
// The pointer is the middle AND mask; the scale is the begin / blank middle / end characters.
// The dots are 2 pixels apart, also across the ~1 pixel gap between characters, so the scale looks
// even on a real display (best with  #define SMOOTH_PROGRESS_DIAL_GAP 1).

#include "barstyle.h"

// Usage:  LCD barDisplay(lcd, barStyleDial);   SmoothDialBar dial(barDisplay, 16, 0, 1);
// To keep this style in FLASH: put  #define BAR_STYLE_DIAL_IN_PROGMEM  (this style only)
// or  #define BAR_STYLES_IN_PROGMEM  (all styles) BEFORE including this header, and wrap it:
//          LCD barDisplay(lcd, inPROGMEM(barStyleDial));

#if (defined BAR_STYLE_DIAL_IN_PROGMEM) || (defined BAR_STYLES_IN_PROGMEM)
static const PROGMEM struct barstyle
#else
static const struct barstyle
#endif

barStyleDial = {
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
        { // startORmask
            0b00000,
            0b00000,
            0b00000,
            0b00000,
            0b10000,
            0b10000,
            0b10000,
            0b10101}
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
        { // endORmask
            0b00000,
            0b00000,
            0b00000,
            0b00000,
            0b00001,
            0b00001,
            0b00001,
            0b10101}
    },
    {
        { // middleANDmask: the dial pointer
            0b11111,
            0b01110,
            0b00100,
            0b00100,
            0b00000,
            0b00000,
            0b00000,
            0b00000},
        { // middleORmask: the scale
            0b00000,
            0b00000,
            0b00000,
            0b00000,
            0b00000,
            0b00000,
            0b00000,
            0b10101}
    },
    0, // start offset
    0, // end offset
    0  // direction: horizontal
};

#endif // BAR_STYLE_DIAL
