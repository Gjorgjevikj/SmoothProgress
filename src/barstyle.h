#ifndef BAR_STYLE_STRUCT
#define BAR_STYLE_STRUCT

// Part of the SmoothProgress library for Arduino
// Defines a structure containing bit-masks defining a style for a smooth progress bar 
// to be used with SmoothProgress library
// https://github.com/Gjorgjevikj/SmoothProgress.git

#include <Arduino.h> // byte, uint8_t, PROGMEM, memcpy_P

// MaskLSBs<N>() is a compile-time bit-mask with the N lowest bits set, e.g. MaskLSBs<5>() == 0b11111
template <uint8_t N>
constexpr uint8_t MaskLSBs()
{
    return MaskLSBs<N - 1>() << 1 | 1;
}

template <>
constexpr uint8_t MaskLSBs<0>()
{
    return 0;
}

template <>
constexpr uint8_t MaskLSBs<1>()
{
    return 1;
}

/// <summary>
/// The look (style) of a progress bar: 49 bytes, in RAM or in FLASH (PROGMEM).
///
/// A bar is drawn from three kinds of characters: the start (begin) character, the middle
/// characters and the end character. Each kind has two 8-row bitmaps (one byte per pixel row,
/// bit 4 = leftmost pixel, bit 0 = rightmost pixel):
///   [ANDmask] pixels that MAY be lit when that part of the bar is filled (the inside of the bar);
///             pixels that are 0 here stay dark, which leaves a margin inside the frame
///   [ORmask]  pixels that are ALWAYS lit, filled or not (the frame)
/// A displayed pixel is:  (filled AND ANDmask) OR ORmask
///
/// Example: middle character of BarStyle1 (square frame, 1 pixel margin):
/// ```
///      ANDmask   ORmask    empty     full
///      .....     #####     #####     #####
///      .....     .....     .....     .....
///      #####     .....     .....     #####
///      #####  +  .....  -> .....  or #####
///      #####     .....     .....     #####
///      #####     .....     .....     #####
///      .....     .....     .....     .....
///      .....     #####     #####     #####
/// ```
///
/// stylePar.startOffset / endOffset: pixels (0..7) at the start / end of the bar that are frame or
///   margin and can never be filled. They are subtracted from the bar's size().
/// stylePar.dir: Horizontal (0) or Vertical (1).
///
/// Online editors for drawing the bitmaps:
///   https://tusindfryd.github.io/screenduino/  and  https://maxpromer.github.io/LCD-Character-Creator/
/// </summary>
struct barstyle
{
    enum dotMatrixDim : byte { CharPatRows = 8, CharPatCols = 5 };  // pixels in one LCD character
    enum bitMasks : byte { AllRows = MaskLSBs<CharPatRows>(), AllCols = MaskLSBs<CharPatCols>() };
    enum andOrMaskIndex : byte { ANDmask, ORmask };                 // first index of the mask arrays
    enum orientation : byte { Horizontal, Vertical };               // values of stylePar.dir
    uint8_t startMask[2][CharPatRows];  // first character: left (horizontal) / bottom (vertical)
    uint8_t endMask[2][CharPatRows];    // last character: right (horizontal) / top (vertical)
    uint8_t middleMask[2][CharPatRows]; // all characters in between
    struct bspar
    {
        unsigned char startOffset : 3;  // unfillable pixels at the start, 0..7
        unsigned char endOffset : 3;    // unfillable pixels at the end, 0..7
        unsigned char dir : 2;          // barstyle::Horizontal or barstyle::Vertical
    } stylePar;
};

#endif //BAR_STYLE_STRUCT