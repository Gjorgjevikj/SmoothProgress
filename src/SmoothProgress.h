/**
  @file SmoothProgress.h
  @brief SmoothProgress library: up to 4 independent smooth progress bars on character LCD displays for Arduino

  @author Dejan Gjorgjevikj
  @version 1.5.0

Smooth progress bars for character LCD displays (Hitachi HD44780 compatible, e.g. 16x2, 20x4).
Works on top of LiquidCrystal, LiquidCrystal_I2C, hd44780 or any similar library whose LCD class
provides write(uint8_t), setCursor(col, row) and createChar(slot, uint8_t[8]).

Quick reference (see examples/HelloProgress for a complete sketch):
\code
    #include <LiquidCrystal_I2C.h>          // 1. the LCD library FIRST
    #include <SmoothProgress.h>             // 2. then this library
    #include <BarStyle1.h>                  // 3. then one (or more) styles

    LiquidCrystal_I2C lcd(0x27, 16, 2);
    LCD barDisplay(lcd, barStyle1);                 // LCD + style
    SmoothProgressBar bar(barDisplay, 16, 0, 1);    // length 16, column 0, row 1, id 0

    setup(): lcd.init(); barDisplay.begin();
    loop():  bar.showProgressPct(percent);          // 0..100
\endcode

How it works:
The LCD has only 8 user-definable characters (CGRAM slots 0..7). Slots 0..3 hold the 4 characters
shared by all bars on one display (blank middle, full middle, begin edge, end edge); slot 4+id holds
the partially filled "growing edge" of bar `id`. Hence: at most 4 bars per display, and all bars on
one display share the same style.

Optimized display updates (optional):
By default every showProgress call sends all characters of the bar to the LCD. Define
SMOOTH_PROGRESS_OPTIMIZED_DISPLAY before including this header and each bar remembers what it
shows, so a call only sends the characters that changed (usually 1 or 2), and nothing at all when
the value is the same. This is much faster, especially over I2C. Each bar remembers only the value
it shows (1 byte of RAM), and the flash size stays about the same:
\code
    #define SMOOTH_PROGRESS_OPTIMIZED_DISPLAY   // BEFORE including SmoothProgress.h
    #include <SmoothProgress.h>
\endcode
Only bars that stay in place profit: setPosition() and setLength() make the next update redraw the
whole bar. If anything else overwrites the bar on the screen (e.g. lcd.clear() or lcd.print()), call
bar.invalidate() so the next showProgress redraws it completely. After setStyle() the shared
characters change on the screen at once, and each bar's partial character on its next value change;
call bar.invalidate() too if the bar may be shown again at the same value, or when switching between
horizontal and vertical styles.

Dials (DialBar / SmoothDialBar):
A pointer moving along a scale, like the tuning dial of an old radio:
    [begin][blank][blank][left part][right part][blank][blank][end]
The pointer image is the middle AND mask of the style (one character at most) and moves one pixel at a
time, so it is usually split over two characters, which use CGRAM slots 4+id and 5+id. See
examples/DialBar and the styles BarStyleDial.h / BarStyleDialV.h.

Gaps between characters (optional):
A real LCD has a gap of about one pixel between neighbouring characters. Define SMOOTH_PROGRESS_GAP 1
before including this header to count it as one pixel position that is never visible, for progress
bars and dials alike, so the motion has an even speed across character borders. The values given to
showProgress() then count the gaps too (size() grows by one per gap).

Known limitations:
 - at most 4 independent progress bars per display (ids 0..3); a dial takes two ids
 - all progress bars on one LCD share the same style
 - without SMOOTH_PROGRESS_OPTIMIZED_DISPLAY, every showProgress call redraws all characters of the
   bar (call it only when the value changes)
 - conflicts with other libraries that also use the user-definable characters

This library is distributed in the hope that it will be useful, but
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE either express or implied.
Distributed under: GPL 3.0 License

https://github.com/Gjorgjevikj/SmoothProgress.git
*/

#ifndef SMOOTH_PROGRESS_H
#define SMOOTH_PROGRESS_H

// Library version. Use the numeric macros for compile-time checks, e.g.
//   #if SMOOTH_PROGRESS_VERSION_MAJOR > 1 || SMOOTH_PROGRESS_VERSION_MINOR >= 1
#define SMOOTH_PROGRESS_VERSION_MAJOR 1
#define SMOOTH_PROGRESS_VERSION_MINOR 5
#define SMOOTH_PROGRESS_VERSION_PATCH 0
#define SMOOTH_PROGRESS_VER 1.5.0   // legacy, kept for compatibility (not usable in #if)

#include "barstyle.h"

// Try to determine which LCD library was included. The LCD library's header must be
// included BEFORE SmoothProgress.h, because detection relies on its include guard.
#if defined(LiquidCrystal_I2C_h)
#define LCD_OBJ LiquidCrystal_I2C
#elif defined(hd44780_I2Cexp_h)
#define LCD_OBJ hd44780_I2Cexp
#elif defined(hd44780_HC1627_I2C_h)
#define LCD_OBJ hd44780_HC1627_I2C
#elif defined(hd44780_I2Clcd_h)
#define LCD_OBJ hd44780_I2Clcd
#elif defined(FDB_LIQUID_CRYSTAL_I2C_H)
#define LCD_OBJ LiquidCrystal_I2C
#elif defined(LiquidCrystal_h)
#define LCD_OBJ LiquidCrystal
#else
#define LCD_OBJ ERROR_NO_LCD_OBJ
#error "No supported LiquidCrystal library included. Include your LCD library (e.g. <LiquidCrystal.h> or <LiquidCrystal_I2C.h>) BEFORE <SmoothProgress.h>"
#endif

// Where the bit-masks of a bar style are stored: in RAM (SRAM) or in FLASH (PROGMEM).
namespace SmoothProgressMem
{
    enum MemoryType : byte { InRAM = 0, InFLASH = 1 };
}

// Legacy global names, kept so existing sketches still compile.
// Define SMOOTH_PROGRESS_NO_LEGACY_NAMES before including this header to avoid them
// (they are skipped automatically where FLASH is already a macro, e.g. on STM32 cores).
#ifndef SMOOTH_PROGRESS_NO_LEGACY_NAMES
#ifndef FLASH
enum MemoryType { RAM = 0, FLASH = 1, DATA = 0, PROG = 1 };
#endif
#endif

/// <summary>
/// Marks a bar style as stored in FLASH (PROGMEM).
/// If a style is defined with `static const PROGMEM struct barstyle ...` (or a BarStyleXX.h header is
/// included after `#define BAR_STYLES_IN_PROGMEM`), it MUST be passed wrapped:
/// \code
///     LCD barDisplay(lcd, inPROGMEM(barStyle1));
///     barDisplay.setStyle(inPROGMEM(barStyle2));
/// \endcode
/// Passing a FLASH style without the wrapper compiles, but shows garbage characters.
/// </summary>
class inPROGMEM
{
public:
    /// <param name="bs">the barstyle structure stored in FLASH (PROGMEM)</param>
    inPROGMEM(const barstyle& bs) : bsp(&bs) {}
    inline const barstyle* unwrap() const { return bsp; }
private:
    const barstyle* bsp;
};

/// <summary>
/// Binds one LCD display to one progress bar style (all bars on one display share the style).
/// Usually used through the typedef `LCD` (or `SmoothProgressDisplay`).
/// </summary>
/// <typeparam name="LcdT">the class of the LCD object, e.g. LiquidCrystal or LiquidCrystal_I2C</typeparam>
template <class LcdT = LCD_OBJ>
class BarDisplay
{
public:
    // CGRAM slots (user-definable character codes 0..7) used for drawing the bars.
    // Slots 0..3 are shared by all bars on this display; slot ProgBarCharPartial + id (4..7)
    // holds the partially filled character of bar `id`. Unused slots (e.g. 5..7 when only
    // bar 0 is used) are free for your own lcd.createChar() characters.
    enum UDCharCode : byte { ProgBarCharBlank = 0, ProgBarCharFull, ProgBarCharBegin, ProgBarCharEnd, ProgBarCharPartial };

    /// <summary>
    /// Creates the display/style pair. Does not touch the hardware: call begin() in setup().
    /// </summary>
    /// <param name="displ">the LCD object created with your LCD library</param>
    /// <param name="bs">bar style stored in RAM, e.g. barStyle1</param>
    BarDisplay(LcdT& displ, const barstyle& bs) : disp(displ), barStyle(&bs), styleMemPlacement(SmoothProgressMem::InRAM) { }

    /// <summary>
    /// Creates the display/style pair for a style stored in FLASH. Call begin() in setup().
    /// </summary>
    /// <param name="displ">the LCD object created with your LCD library</param>
    /// <param name="wrapped">bar style stored in FLASH, wrapped: inPROGMEM(barStyle1)</param>
    BarDisplay(LcdT& displ, const inPROGMEM& wrapped) : disp(displ), barStyle(wrapped.unwrap()), styleMemPlacement(SmoothProgressMem::InFLASH) { }

    BarDisplay(const BarDisplay&) = delete;
    BarDisplay& operator=(const BarDisplay&) = delete;

    /// <summary>
    /// Access to the underlying LCD object (for setCursor, print, clear, ...)
    /// </summary>
    /// <returns>a reference to the LCD display object</returns>
    inline LcdT & display() const
    {
        return disp;
    }

    /// <summary>
    /// Access to the bar style structure. If the style is in FLASH, the returned reference points to
    /// PROGMEM and its contents must not be read directly (comparing addresses is fine).
    /// </summary>
    /// <returns>reference to the barstyle structure used on this display</returns>
    inline const barstyle& getStyle() const
    {
        return *barStyle;
    }

    /// <summary>
    /// Changes the style of all progress bars on this display (stored in RAM) and reloads the characters.
    /// The bars change appearance on their next showProgress call. With SMOOTH_PROGRESS_OPTIMIZED_DISPLAY,
    /// call invalidate() on a bar that may be shown again at the same value (see the file header).
    /// </summary>
    /// <param name="bs">barstyle structure stored in RAM</param>
    void setStyle(const barstyle& bs)
    {
        barStyle = &bs;
        styleMemPlacement = SmoothProgressMem::InRAM;
        begin();
    }

    /// <summary>
    /// Changes the style of all progress bars on this display (stored in FLASH) and reloads the characters.
    /// </summary>
    /// <param name="wrapped">barstyle structure stored in FLASH, wrapped: inPROGMEM(barStyleX)</param>
    void setStyle(const inPROGMEM& wrapped)
    {
        barStyle = wrapped.unwrap();
        styleMemPlacement = SmoothProgressMem::InFLASH;
        begin();
    }

    /// <summary>
    /// Returns the style parameters (offsets and orientation), reading them from RAM or FLASH as needed.
    /// </summary>
    /// <returns>a copy of the bspar structure of the current style</returns>
    barstyle::bspar stylePar() const
    {
        if (styleMemPlacement == SmoothProgressMem::InRAM)
        {
            return barStyle->stylePar;
        }
        barstyle::bspar p;
        memcpy_P(&p, &(barStyle->stylePar), sizeof(p));
        return p;
    }

    /// <summary>
    /// Pixels at the start (left/bottom) of the bar taken by the frame and margin of the style
    /// </summary>
    /// <returns>start offset in pixels (0..7)</returns>
    inline int styleStartOffset() const
    {
        return stylePar().startOffset;
    }

    /// <summary>
    /// Pixels at the end (right/top) of the bar taken by the frame and margin of the style
    /// </summary>
    /// <returns>end offset in pixels (0..7)</returns>
    inline int styleEndOffset() const
    {
        return stylePar().endOffset;
    }

    /// <summary>
    /// Returns the orientation of the progress bars of this style
    /// </summary>
    /// <returns>barstyle::Horizontal (0) or barstyle::Vertical (1)</returns>
    inline uint8_t styleOrientation() const
    {
        return stylePar().dir;
    }

    /// <summary>
    /// Loads the 4 shared bar characters into the LCD (CGRAM slots 0..3).
    /// Call it in setup() AFTER the LCD library's own begin()/init().
    /// Writing CGRAM leaves the LCD's address pointer in character memory, so the cursor is moved to
    /// (0,0) afterwards; otherwise the next lcd.print() would overwrite the custom characters.
    /// </summary>
    void begin() const
    {
        // the blank piece in the middle (frame only)
        createChar(ProgBarCharBlank, (barStyle->middleMask[barstyle::ORmask]));
        // the completely filled piece in the middle
        createChar(ProgBarCharFull, barStyle->middleMask);
        // the full piece at the beginning (left edge of a horizontal bar, bottom of a vertical one)
        createChar(ProgBarCharBegin, barStyle->startMask);
        // the blank piece at the end (right edge of a horizontal bar, top of a vertical one)
        createChar(ProgBarCharEnd, (barStyle->endMask[barstyle::ORmask]));
        // back to display memory (see above)
        disp.setCursor(0, 0);
    }

    /// <summary>
    /// Creates a partially filled user-defined character in the CGRAM of the LCD display
    /// </summary>
    /// <param name="udChr">character code (CGRAM slot) 0..7</param>
    /// <param name="xMask">AND and OR masks of the style (in RAM or FLASH, as the style)</param>
    /// <param name="mask">fill mask: the set bits mark which pixel columns (horizontal) or rows (vertical) are filled</param>
    void makeChar(byte udChr, const uint8_t xMask[2][barstyle::CharPatRows], uint8_t mask) const
    {
        uint8_t t[barstyle::CharPatRows];
        if (styleMemPlacement == SmoothProgressMem::InRAM)
        {
            makeCharMask(t, xMask, mask);
        }
        else // in FLASH: copy both masks to RAM first
        {
            uint8_t tao[2][barstyle::CharPatRows];
            memcpy_P(tao, xMask, sizeof(tao));
            makeCharMask(t, tao, mask);
        }
        disp.createChar(udChr, t);
    }

    // The part of a bar a character is in (selects its background in makeOverlayChar)
    enum CellKind : byte { CellBegin, CellMiddle, CellEnd };

    /// <summary>
    /// Creates a character showing the background of one part of the bar with extra pixels on top,
    /// as used by DialBar. The backgrounds are the shared characters loaded by begin(): the begin
    /// character (start AND|OR), the blank middle (middle OR) and the end character (end OR).
    /// </summary>
    /// <param name="udChr">character code (CGRAM slot) 0..7</param>
    /// <param name="kind">CellBegin, CellMiddle or CellEnd</param>
    /// <param name="overlay">pixels to add, one byte per pixel row (in RAM)</param>
    void makeOverlayChar(byte udChr, byte kind, const uint8_t overlay[barstyle::CharPatRows]) const
    {
        uint8_t t[2][barstyle::CharPatRows];
        readMasks(t, kind == CellBegin ? barStyle->startMask : (kind == CellEnd ? barStyle->endMask : barStyle->middleMask));
        for (byte i = 0; i < barstyle::CharPatRows; i++)
        {
            t[barstyle::ORmask][i] |= overlay[i] | (kind == CellBegin ? t[barstyle::ANDmask][i] : 0);
        }
        disp.createChar(udChr, t[barstyle::ORmask]);
    }

    /// <summary>
    /// Copies the middle AND mask of the style (the pointer image of a DialBar) to RAM
    /// </summary>
    /// <param name="out">8 bytes, one per pixel row</param>
    void readPointer(uint8_t out[barstyle::CharPatRows]) const
    {
        uint8_t t[2][barstyle::CharPatRows];
        readMasks(t, barStyle->middleMask);
        memcpy(out, t[barstyle::ANDmask], barstyle::CharPatRows);
    }

protected:
    // Copies both masks of one part of the style to RAM
    void readMasks(uint8_t out[2][barstyle::CharPatRows], const uint8_t xMask[2][barstyle::CharPatRows]) const
    {
        if (styleMemPlacement == SmoothProgressMem::InRAM)
            memcpy(out, xMask, 2 * barstyle::CharPatRows);
        else
            memcpy_P(out, xMask, 2 * barstyle::CharPatRows);
    }

    /// <summary>
    /// Builds the bitmap of a partially filled character:
    ///   pixel = (filled AND inside-the-frame) OR frame
    /// </summary>
    /// <param name="out">output bitmap, one byte per pixel row (bit 4 = leftmost pixel)</param>
    /// <param name="xMask">[ANDmask] pixels that may be filled, [ORmask] pixels always on (the frame)</param>
    /// <param name="mask">fill mask (see makeChar)</param>
    void makeCharMask(uint8_t out[barstyle::CharPatRows], const uint8_t xMask[2][barstyle::CharPatRows], uint8_t mask) const
    {
        if (styleOrientation() == barstyle::Vertical)
        {
            // vertical: bit i of mask says whether pixel row i is filled
            // (row 0 is the top row of the character; the bar grows upwards)
            for (byte i = 0; i < barstyle::CharPatRows; i++, mask >>= 1)
            {
                out[i] = (mask & 1) ? (xMask[barstyle::ANDmask][i] | xMask[barstyle::ORmask][i]) : xMask[barstyle::ORmask][i];
            }
        }
        else // Horizontal: the same column mask applies to every pixel row
        {
            for (byte i = 0; i < barstyle::CharPatRows; i++)
            {
                out[i] = (mask & xMask[barstyle::ANDmask][i]) | xMask[barstyle::ORmask][i];
            }
        }
    }

    /// <summary>
    /// Creates a user defined character in the CGRAM of the LCD display from a ready bitmap
    /// </summary>
    /// <param name="udChr">character code (CGRAM slot) 0..7</param>
    /// <param name="bitMask">8-byte bitmap of the character (in RAM or FLASH, as the style)</param>
    void createChar(byte udChr, const uint8_t bitMask[barstyle::CharPatRows]) const
    {
        if (styleMemPlacement == SmoothProgressMem::InRAM)
        {
            disp.createChar(udChr, const_cast<uint8_t*>(bitMask));
        }
        else // in FLASH
        {
            uint8_t ta[barstyle::CharPatRows];
            memcpy_P(ta, bitMask, sizeof(ta));
            disp.createChar(udChr, ta);
        }
    }

    /// <summary>
    /// Creates a completely filled user defined character: ANDmask | ORmask
    /// </summary>
    /// <param name="udChr">character code (CGRAM slot) 0..7</param>
    /// <param name="xMask">AND and OR masks of the style (in RAM or FLASH, as the style)</param>
    void createChar(byte udChr, const uint8_t xMask[2][barstyle::CharPatRows]) const
    {
        uint8_t tao[2][barstyle::CharPatRows];
        if (styleMemPlacement == SmoothProgressMem::InRAM)
        {
            memcpy(tao, xMask, sizeof(tao));
        }
        else // in FLASH
        {
            memcpy_P(tao, xMask, sizeof(tao));
        }
        for (byte i = 0; i < barstyle::CharPatRows; i++)
        {
            tao[barstyle::ANDmask][i] |= tao[barstyle::ORmask][i];
        }
        disp.createChar(udChr, tao[barstyle::ANDmask]);
    }

    LcdT & disp;                                    // the LCD display object
    const barstyle* barStyle;                       // the bar style (address in RAM or in FLASH)
    SmoothProgressMem::MemoryType styleMemPlacement; // where *barStyle is stored
};

// Pixels between two neighbouring characters that the bars count as part of the image.
// 0 (default): only the pixels of the 5x8 character matrices count; a bar moves straight from the last
//    pixel column (row) of one character to the first one of the next, as if the characters touched.
// 1: the (about 1 pixel wide) gap between the characters of a real display counts too, as a position
//    where nothing can be drawn: a ProgressBar takes one invisible step there after filling a character,
//    and a DialBar pointer moves through it with that part of the pointer hidden. The motion then has
//    an even speed across character borders. size() grows by one per gap.
// Define it BEFORE including SmoothProgress.h, e.g.  #define SMOOTH_PROGRESS_GAP 1
// (SMOOTH_PROGRESS_DIAL_GAP is accepted as another name.)
#ifndef SMOOTH_PROGRESS_GAP
#ifdef SMOOTH_PROGRESS_DIAL_GAP
#define SMOOTH_PROGRESS_GAP SMOOTH_PROGRESS_DIAL_GAP
#else
#define SMOOTH_PROGRESS_GAP 0
#endif
#endif

/// <summary>
/// Position and size of a progress bar on the display
/// </summary>
class BarPos
{
public:
    enum Limits : byte
    {
        EdgeChars = 2,   // every bar has a begin and an end character
        MinLength = 2,   // shortest possible bar, in characters
        MaxLength = 40,  // longest possible bar, in characters (the widest HD44780 line is 40)
        MaxColumn = 39,  // highest column (the widest HD44780 line has columns 0..39)
        MaxRow    = 3,   // highest row (2-bit field), i.e. up to 4-line displays
        MaxBars   = 4    // bars per display, ids 0..3
    };

    /// <summary>
    /// Constructs the position/size of a progress bar
    /// </summary>
    /// <param name="length">length in characters, 2..40 (clamped to this range)</param>
    /// <param name="col">column of the first character, 0..39</param>
    /// <param name="row">row of the first character, 0..3</param>
    /// <param name="id">bar id 0..3 (selects the CGRAM slot 4+id)</param>
    BarPos(byte length, byte col, byte row, byte id = 0)
        : par(ProgBarPar{ col, row, clampLength(length), id }) { }

    /// <summary>
    /// Sets the length of the progress bar
    /// </summary>
    /// <param name="length">length in characters, clamped to 2..40</param>
    inline void setLength(int length)
    {
        par.len = clampLength(length);
        invalidate();
    }

    /// <summary>
    /// Gets the length of the progress bar
    /// </summary>
    /// <returns>the length of the progress bar in characters</returns>
    inline int getLength() const
    {
        return par.len;
    }

    /// <summary>
    /// Moves the progress bar. (col,row) is the position of its FIRST character: the leftmost one of
    /// a horizontal bar, the BOTTOM one of a vertical bar. The bar is drawn there on the next showProgress
    /// call; the old position is not erased (use lcd.clear() or print spaces over it).
    /// </summary>
    /// <param name="col">column 0..39</param>
    /// <param name="row">row 0..3</param>
    inline void setPosition(byte col, byte row)
    {
        par.col = col;
        par.row = row;
        invalidate();
    }

    /// <returns>the column of the first character of the bar</returns>
    inline uint8_t col() const
    {
        return par.col;
    }

    /// <returns>the row of the first character of the bar</returns>
    inline uint8_t row() const
    {
        return par.row;
    }

    /// <returns>the id (0..3) of the bar</returns>
    inline uint8_t id() const
    {
        return par.id;
    }

    /// <summary>
    /// Forces a complete redraw of the bar on the next showProgress call. Needed only with
    /// SMOOTH_PROGRESS_OPTIMIZED_DISPLAY, after something else wrote over the bar on the screen
    /// (lcd.clear(), lcd.print(), ...), or after setStyle() if the bar may be shown again at the
    /// same value. setPosition() and setLength() do it automatically. Without
    /// SMOOTH_PROGRESS_OPTIMIZED_DISPLAY this does nothing.
    /// </summary>
    inline void invalidate()
    {
#ifdef SMOOTH_PROGRESS_OPTIMIZED_DISPLAY
        lastVal = NotDrawn;
#endif
    }

protected:
    enum : byte { Gap = SMOOTH_PROGRESS_GAP }; // see SMOOTH_PROGRESS_GAP

    // pixels per character along the bar: the character itself plus the gap after it
    static byte cellStep(bool vertical)
    {
        return (vertical ? barstyle::CharPatRows : barstyle::CharPatCols) + Gap;
    }

    static byte clampLength(int length)
    {
        return length < MinLength ? (byte)MinLength : (length > MaxLength ? (byte)MaxLength : (byte)length);
    }

    // packed into 2 bytes; out-of-range values are truncated by the bit widths
    struct ProgBarPar
    {
        byte col : 6; // column of the first character, 0..39 (MaxColumn)
        byte row : 2; // row of the first character, 0..3
        byte len : 6; // length in characters, 2..40 (MaxLength)
        const byte id : 2; // bar id, 0..3
    } par;
#ifdef SMOOTH_PROGRESS_OPTIMIZED_DISPLAY
    // The value shown by the last update (in pixels, as passed to showProg). This is all a bar
    // remembers: the old and the new value give the characters that changed. One byte is enough:
    // a horizontal bar is at most MaxLength = 40 characters (40*5 = 200 pixels), a vertical one at
    // most 4 rows (4*8 = 32). NotDrawn means "unknown, redraw completely"; it is also used for a
    // value that does not fit (only a vertical bar longer than any display, up to 40*8 = 320, can
    // produce one), which then simply is not optimized.
    enum : uint8_t { NotDrawn = 255 };
    uint8_t lastVal = NotDrawn;

    // Remembers `val` as the value on the screen (NotDrawn if it does not fit in a byte)
    inline void rememberVal(int val)
    {
        lastVal = (val >= 0 && val < NotDrawn) ? (uint8_t)val : (uint8_t)NotDrawn;
    }
#endif
};

/// <summary>
/// A smooth progress bar. Usually used through the typedef `SmoothProgressBar`.
/// </summary>
/// <typeparam name="BarDisplayT">the BarDisplay class of the display it is drawn on</typeparam>
template < class BarDisplayT >
class ProgressBar : public BarPos
{
public:
    /// <summary>
    /// Creates a progress bar (nothing is drawn until showProgress/showProgressPct is called)
    /// </summary>
    /// <param name="disp">the BarDisplay (LCD) object the bar is drawn on</param>
    /// <param name="length">length in characters, 2..40 (clamped). Horizontal: width; vertical: height</param>
    /// <param name="col">column of the FIRST character, 0-based (same order as lcd.setCursor(col, row))</param>
    /// <param name="row">row of the FIRST character, 0..3. For a vertical bar this is the BOTTOM row,
    ///                   so it must be at least length-1, or the bar runs off the top of the screen</param>
    /// <param name="id">0..3. Every bar on the same display needs its own id; bars sharing an id
    ///                  overwrite each other's partially filled character</param>
    ProgressBar(BarDisplayT& disp, byte length, byte col, byte row, byte id = 0)
        : BarPos(length, col, row, id), barDisp(disp) { }

    /// <summary>
    /// Number of pixels that can be filled: the largest value accepted by showProgress().
    /// Horizontal: length*5 pixel columns, vertical: length*8 pixel rows, minus the frame/margin offsets of the style.
    /// With SMOOTH_PROGRESS_GAP 1 the length-1 gaps between the characters count too.
    /// </summary>
    /// <returns>the size of the fillable area in pixels</returns>
    unsigned int size() const
    {
        const barstyle::bspar barStylePar = barDisp.stylePar();
        return par.len * cellStep(barStylePar.dir) - Gap - barStylePar.startOffset - barStylePar.endOffset;
    }

    /// <summary>
    /// Draws the bar filled with `val` pixels (left to right, or bottom to top for vertical bars)
    /// </summary>
    /// <param name="val">filled pixels, 0..size(); values outside this range are clamped. With
    /// SMOOTH_PROGRESS_GAP 1 the gaps between characters count as pixels too (filling one changes nothing
    /// on the screen)</param>
    /// <remarks>Redraws all characters of the bar on every call, unless SMOOTH_PROGRESS_OPTIMIZED_DISPLAY
    /// is defined (then only the characters that changed are sent)</remarks>
    void showProgress(int val)
    {
        const int maxVal = (int)size();
        if (val < 0) val = 0;
        if (val > maxVal) val = maxVal;
        val += barDisp.styleStartOffset();
        if (Gap) // count only the pixels inside the characters: a value in a gap shows as the full character before it
        {
            const bool vertical = barDisp.styleOrientation();
            const byte cellDim = vertical ? barstyle::CharPatRows : barstyle::CharPatCols;
            const byte step = cellStep(vertical);
            const byte inCell = val % step;
            val = (val / step) * cellDim + (inCell < cellDim ? inCell : cellDim);
        }
        showProg(val, par.id);
    }

    /// <summary>
    /// Draws the bar filled to `pct` percent
    /// </summary>
    /// <param name="pct">0..100; values outside this range are clamped</param>
    /// <remarks>Redraws all characters of the bar on every call, unless SMOOTH_PROGRESS_OPTIMIZED_DISPLAY
    /// is defined (then only the characters that changed are sent)</remarks>
    void showProgressPct(int pct)
    {
        if (pct < 0) pct = 0;
        if (pct > 100) pct = 100;
        showProgress((int)(((long)pct * size()) / 100)); // long: avoids 16-bit overflow on AVR
    }

    /// <summary>
    /// Draws the bar for a value in any range, e.g. showProgressRange(analogRead(A0), 0, 1023).
    /// minVal shows an empty bar, maxVal a full one; a reversed range (minVal > maxVal) works too.
    /// </summary>
    /// <param name="value">the value to show; clamped to the range</param>
    /// <param name="minVal">value shown as an empty bar</param>
    /// <param name="maxVal">value shown as a full bar</param>
    void showProgressRange(long value, long minVal, long maxVal)
    {
        long long span = (long long)maxVal - minVal;
        long long pos = (long long)value - minVal;
        if (span == 0)
            return;
        if (span < 0) // reversed range
        {
            span = -span;
            pos = -pos;
        }
        if (pos < 0) pos = 0;
        if (pos > span) pos = span;
        showProgress((int)((pos * size()) / span));
    }

protected:
#ifndef SMOOTH_PROGRESS_OPTIMIZED_DISPLAY
    /// <summary>
    /// Draws the bar on the LCD:  [begin][full ... full][partial][blank ... blank][end]
    /// </summary>
    /// <param name="val">filled pixels counted from the outer edge of the frame (i.e. including startOffset)</param>
    /// <param name="id">the id of the progress bar 0..3, selects CGRAM slot ProgBarCharPartial+id</param>
    void showProg(int val, byte id)
    {
        const barstyle::bspar barStylePar = barDisp.stylePar();
        const bool vertical = barStylePar.dir;
        // pixels per character along the bar: 5 columns horizontally, 8 rows vertically
        const byte cellDim = vertical ? barstyle::CharPatRows : barstyle::CharPatCols;
        const byte partialChar = BarDisplayT::ProgBarCharPartial + id;
        const int len = par.len;

        // rem = pixels still EMPTY in the character currently being filled (1..cellDim).
        // mask = AllCols << rem keeps only the (cellDim - rem) leftmost pixel columns (bit 4 is the
        // leftmost pixel; bits shifted beyond bit 4 are dropped by the 5-bit AND masks).
        // Vertically the same shift selects rows, which makeCharMask() reads LSB first.
        const byte rem = (cellDim - (val % cellDim));
        uint8_t mask = vertical ? (barstyle::AllRows << rem) : (barstyle::AllCols << rem);

        // middle characters (between the begin and end characters): full / partial / blank
        int fullCnt = val / cellDim - 1;                     // -1: the begin character comes first
        if (fullCnt < 0) fullCnt = 0;
        if (fullCnt > len - EdgeChars) fullCnt = len - EdgeChars;
        const bool partial = (val > cellDim && val < (len - 1) * cellDim); // growing edge in the middle
        int blankCnt = len - EdgeChars - fullCnt - (partial ? 1 : 0);
        if (blankCnt < 0) blankCnt = 0;

        // Prepare the partial character. The growing edge can be in the begin character, in the
        // middle, or in the end character, and each case uses that part's masks.
        if (val < cellDim) // still filling the begin character
        {
            barDisp.makeChar(partialChar, barDisp.getStyle().startMask, mask);
        }
        if (partial)
        {
            barDisp.makeChar(partialChar, barDisp.getStyle().middleMask, mask);
        }
        if (val > (len - 1) * cellDim) // filling the end character
        {
            if (val >= len * cellDim) // completely full (rem would be cellDim, i.e. empty)
            {
                mask = vertical ? barstyle::AllRows : barstyle::AllCols;
            }
            barDisp.makeChar(partialChar, barDisp.getStyle().endMask, mask);
        }

        // Draw. Horizontal bars rely on the LCD advancing the cursor after each write;
        // vertical bars move the cursor one row up (--crow) before each character.
        auto& lcd = barDisp.display();
        byte crow = par.row;
        lcd.setCursor(par.col, crow);
        lcd.write((val < cellDim) ? partialChar : (byte)BarDisplayT::ProgBarCharBegin);

        while (fullCnt-- > 0)
        {
            if (vertical)
                lcd.setCursor(par.col, --crow);
            lcd.write((byte)BarDisplayT::ProgBarCharFull);
        }
        if (partial)
        {
            if (vertical)
                lcd.setCursor(par.col, --crow);
            lcd.write(partialChar);
        }
        while (blankCnt-- > 0)
        {
            if (vertical)
                lcd.setCursor(par.col, --crow);
            lcd.write((byte)BarDisplayT::ProgBarCharBlank);
        }
        if (vertical)
            lcd.setCursor(par.col, --crow);
        lcd.write((val > (len - 1) * cellDim) ? partialChar : (byte)BarDisplayT::ProgBarCharEnd);
    }

#else // SMOOTH_PROGRESS_OPTIMIZED_DISPLAY

    // Which part of the style the partial character (CGRAM slot 4+id) is made of.
    enum PartialPart : byte { NoPartial, PartialStart, PartialMiddle, PartialEnd };

    /// <summary>
    /// Finds where the growing edge of the bar is for `val` and the fill mask of that character
    /// (the same masks the default showProg() uses).
    /// </summary>
    /// <returns>the part of the style the partial character is made of, or NoPartial</returns>
    static PartialPart partialFor(int val, int len, byte cellDim, bool vertical, uint8_t& mask)
    {
        const uint8_t all = vertical ? barstyle::AllRows : barstyle::AllCols;
        mask = all << (cellDim - (val % cellDim));
        if (val < cellDim)
            return PartialStart;
        if (val > (len - 1) * cellDim)
        {
            if (val >= len * cellDim)
                mask = all;
            return PartialEnd;
        }
        if (val % cellDim)
            return PartialMiddle;
        return NoPartial; // the edge falls exactly between two middle characters
    }

    /// <summary>
    /// The character code shown in character `i` (0 = begin ... len-1 = end) of a bar filled to `val`
    /// </summary>
    static byte cellCode(int val, int i, int len, byte cellDim, byte partialChar)
    {
        if (i == 0)
            return (val < cellDim) ? partialChar : (byte)BarDisplayT::ProgBarCharBegin;
        if (i == len - 1)
            return (val > (len - 1) * cellDim) ? partialChar : (byte)BarDisplayT::ProgBarCharEnd;
        if (val >= (i + 1) * cellDim)
            return (byte)BarDisplayT::ProgBarCharFull;
        if (val > i * cellDim)
            return partialChar;
        return (byte)BarDisplayT::ProgBarCharBlank;
    }

    /// <summary>
    /// Draws the bar on the LCD:  [begin][full ... full][partial][blank ... blank][end],
    /// sending only what differs from the previous call: the partial character's bitmap when it
    /// changed, and only the characters whose code changed.
    /// </summary>
    /// <param name="val">filled pixels counted from the outer edge of the frame (i.e. including startOffset)</param>
    /// <param name="id">the id of the progress bar 0..3, selects CGRAM slot ProgBarCharPartial+id</param>
    void showProg(int val, byte id)
    {
        const barstyle::bspar barStylePar = barDisp.stylePar();
        const bool vertical = barStylePar.dir;
        const byte cellDim = vertical ? barstyle::CharPatRows : barstyle::CharPatCols;
        const byte partialChar = BarDisplayT::ProgBarCharPartial + id;
        const int len = par.len;

        // What is on the screen is known if the bar was drawn before and not moved, resized or
        // invalidated since (those reset lastVal to NotDrawn).
        const bool known = lastVal != NotDrawn;
        if (known && val == lastVal)
            return;

        // The partial character is rebuilt on every change, so it also picks up a new style
        // (setStyle() reloads only the 4 shared characters). Characters already showing it on the
        // screen change with it, without being sent again.
        uint8_t mask;
        const PartialPart part = partialFor(val, len, cellDim, vertical, mask);
        bool cgramWritten = false;
        if (part != NoPartial)
        {
            const barstyle& bs = barDisp.getStyle();
            barDisp.makeChar(partialChar, part == PartialStart ? bs.startMask
                                        : (part == PartialMiddle ? bs.middleMask : bs.endMask), mask);
            cgramWritten = true;
        }

        // The characters whose code changed. Horizontally, consecutive characters need only one
        // setCursor (the LCD advances the cursor after each write); vertically, the bar grows upwards
        // from row par.row, so every character needs its own.
        auto& lcd = barDisp.display();
        int cursorAt = -1; // index of the bar character the LCD cursor is at, -1 = unknown
        for (int i = 0; i < len; i++)
        {
            const byte code = cellCode(val, i, len, cellDim, partialChar);
            if (known && code == cellCode(lastVal, i, len, cellDim, partialChar))
                continue;
            if (vertical)
                lcd.setCursor(par.col, (byte)(par.row - i));
            else if (i != cursorAt)
                lcd.setCursor(par.col + i, par.row);
            lcd.write(code);
            cursorAt = i + 1;
        }
        // createChar leaves the LCD writing to character memory: get back to the screen memory so
        // that a following lcd.print() does not overwrite the custom characters.
        if (cgramWritten && cursorAt < 0)
            lcd.setCursor(par.col, par.row);

        rememberVal(val);
    }
#endif // SMOOTH_PROGRESS_OPTIMIZED_DISPLAY

    const BarDisplayT& barDisp; // the display/style the bar is drawn on
};

/// <summary>
/// A dial (like the frequency pointer of an old radio): a pointer moving along a scale.
/// Usually used through the typedef `SmoothDialBar`.
///
///     [begin][blank][blank][left part][right part][blank][blank][end]
///
/// The pointer image is the middle AND mask of the style (at most one character, 5x8 pixels); the scale
/// is the shared characters (begin, blank middle, end). The pointer moves one pixel at a time, so it is
/// usually split over two neighbouring characters; those two are built from the background of their
/// part of the bar with the shifted pointer on top. Vertical styles move the pointer upwards.
///
/// A dial needs TWO CGRAM slots: 4+id and 5+id, so use id 0..2, and an id one higher than a dial's
/// id must not be used by another bar on the same display (e.g. a dial with id 0 and a progress bar
/// with id 2). The style's startOffset/endOffset keep the pointer that many pixels away from the outer
/// edges of the begin/end characters.
/// </summary>
/// <typeparam name="BarDisplayT">the BarDisplay class of the display it is drawn on</typeparam>
template < class BarDisplayT >
class DialBar : public BarPos
{
public:
    /// <summary>
    /// Creates a dial (nothing is drawn until showProgress/showProgressPct is called)
    /// </summary>
    /// <param name="disp">the BarDisplay (LCD) object the dial is drawn on</param>
    /// <param name="length">length in characters, 2..40 (clamped). Horizontal: width; vertical: height</param>
    /// <param name="col">column of the FIRST character, 0-based</param>
    /// <param name="row">row of the FIRST character, 0..3 (the BOTTOM one of a vertical dial)</param>
    /// <param name="id">0..2: the dial uses CGRAM slots 4+id and 5+id (3 is treated as 2)</param>
    DialBar(BarDisplayT& disp, byte length, byte col, byte row, byte id = 0)
        : BarPos(length, col, row, id), barDisp(disp) { }

    /// <summary>
    /// Number of pointer positions minus one: the largest value accepted by showProgress().
    /// Horizontal: (length-1)*(5+gap), vertical: (length-1)*(8+gap), minus the offsets of the style,
    /// where gap is SMOOTH_PROGRESS_GAP.
    /// </summary>
    /// <returns>the largest pointer position</returns>
    unsigned int size() const
    {
        const barstyle::bspar barStylePar = barDisp.stylePar();
        const int n = (par.len - 1) * cellStep(barStylePar.dir) - barStylePar.startOffset - barStylePar.endOffset;
        return n > 0 ? (unsigned int)n : 0;
    }

    /// <summary>
    /// Moves the pointer to position `val` (0 = left / bottom end of the scale)
    /// </summary>
    /// <param name="val">0..size(); values outside this range are clamped</param>
    void showProgress(int val)
    {
        const int maxVal = (int)size();
        if (val < 0) val = 0;
        if (val > maxVal) val = maxVal;
        showProg(val + barDisp.styleStartOffset());
    }

    /// <summary>
    /// Moves the pointer to `pct` percent of the scale
    /// </summary>
    /// <param name="pct">0..100; values outside this range are clamped</param>
    void showProgressPct(int pct)
    {
        if (pct < 0) pct = 0;
        if (pct > 100) pct = 100;
        showProgress((int)(((long)pct * size()) / 100));
    }

    /// <summary>
    /// Moves the pointer for a value in any range, e.g. showProgressRange(frequency, 880, 1080).
    /// A reversed range (minVal > maxVal) works too.
    /// </summary>
    /// <param name="value">the value to show; clamped to the range</param>
    /// <param name="minVal">value at the start of the scale</param>
    /// <param name="maxVal">value at the end of the scale</param>
    void showProgressRange(long value, long minVal, long maxVal)
    {
        long long span = (long long)maxVal - minVal;
        long long pos = (long long)value - minVal;
        if (span == 0)
            return;
        if (span < 0)
        {
            span = -span;
            pos = -pos;
        }
        if (pos < 0) pos = 0;
        if (pos > span) pos = span;
        showProgress((int)((pos * size()) / span));
    }

protected:
    // CGRAM slot for the pointer in character i: neighbouring characters alternate between the two
    // slots of the dial, so a character keeps its slot while the pointer moves within it, and only its
    // bitmap has to be sent again.
    byte pointerSlot(int i) const
    {
        return BarDisplayT::ProgBarCharPartial + (par.id > 2 ? 2 : par.id) + (i & 1);
    }

    // The character code shown in character i (0 = begin ... len-1 = end) with the pointer at `pos`
    byte cellCode(int pos, int i, byte cellDim, byte step) const
    {
        const int first = pos / step;  // character with the left (lower) part of the pointer
        const byte k = pos % step;     // pixels the pointer is shifted into it
        if ((i == first && k < cellDim) || (i == first + 1 && k > step - cellDim))
            return pointerSlot(i);
        if (i == 0)
            return (byte)BarDisplayT::ProgBarCharBegin;
        if (i == par.len - 1)
            return (byte)BarDisplayT::ProgBarCharEnd;
        return (byte)BarDisplayT::ProgBarCharBlank;
    }

    /// <summary>
    /// Draws the dial with the pointer at `pos`. Without SMOOTH_PROGRESS_OPTIMIZED_DISPLAY all characters
    /// are sent; with it only the characters whose code changed. The scale characters are written first,
    /// then the pointer bitmaps, then the pointer characters, so the old pointer disappears before the
    /// slots are reused.
    /// </summary>
    /// <param name="pos">pointer position counted from the outer edge of the begin character</param>
    void showProg(int pos)
    {
        const bool vertical = barDisp.styleOrientation();
        const byte cellDim = vertical ? barstyle::CharPatRows : barstyle::CharPatCols;
        const byte step = cellStep(vertical);
        const int len = par.len;
#ifdef SMOOTH_PROGRESS_OPTIMIZED_DISPLAY
        const bool known = lastVal != NotDrawn;
        if (known && pos == lastVal)
            return;
#else
        const bool known = false;
        const int lastVal = 0;
#endif
        auto& lcd = barDisp.display();
        int cursorAt = -1; // bar character the LCD cursor is at, -1 = unknown

        // pass 0: scale characters, pass 1: pointer characters
        for (byte pass = 0; pass < 2; pass++)
        {
            if (pass == 1)
            {
                buildPointerChars(pos, cellDim, step, vertical);
                cursorAt = -1; // createChar moved the LCD's address pointer
            }
            for (int i = 0; i < len; i++)
            {
                const byte code = cellCode(pos, i, cellDim, step);
                if ((code >= BarDisplayT::ProgBarCharPartial) != (pass == 1))
                    continue;
                if (known && code == cellCode(lastVal, i, cellDim, step))
                    continue;
                if (vertical)
                    lcd.setCursor(par.col, (byte)(par.row - i));
                else if (i != cursorAt)
                    lcd.setCursor(par.col + i, par.row);
                lcd.write(code);
                cursorAt = i + 1;
            }
        }
        // createChar leaves the LCD writing to character memory: get back to the screen memory
        if (cursorAt < 0)
            lcd.setCursor(par.col, par.row);
#ifdef SMOOTH_PROGRESS_OPTIMIZED_DISPLAY
        rememberVal(pos);
#endif
    }

    // Builds the one or two characters the pointer at `pos` is drawn in
    void buildPointerChars(int pos, byte cellDim, byte step, bool vertical) const
    {
        const int first = pos / step;
        const byte k = pos % step;
        uint8_t ptr[barstyle::CharPatRows];
        uint8_t part[barstyle::CharPatRows];
        barDisp.readPointer(ptr);
        for (byte half = 0; half < 2; half++)
        {
            const int i = first + half;
            if (half == 0 ? (k >= cellDim) : (k <= step - cellDim || i >= par.len))
                continue; // no pointer pixels in this character
            for (byte r = 0; r < barstyle::CharPatRows; r++)
            {
                if (vertical) // moving up: pointer row j appears k rows higher (lower index)
                {
                    const int src = half == 0 ? r + k : r + k - step;
                    part[r] = (src >= 0 && src < barstyle::CharPatRows) ? ptr[src] : 0;
                }
                else // moving right: bit 4 is the leftmost pixel
                {
                    part[r] = half == 0 ? (uint8_t)(ptr[r] >> k)
                                        : (uint8_t)((ptr[r] << (step - k)) & barstyle::AllCols);
                }
            }
            barDisp.makeOverlayChar(pointerSlot(i), i == 0 ? BarDisplayT::CellBegin
                                    : (i == par.len - 1 ? BarDisplayT::CellEnd : BarDisplayT::CellMiddle), part);
        }
    }

    const BarDisplayT& barDisp; // the display/style the dial is drawn on
};

// Convenience names for the auto-detected LCD library (see LCD_OBJ above).
typedef BarDisplay < LCD_OBJ > SmoothProgressDisplay;
typedef ProgressBar < SmoothProgressDisplay > SmoothProgressBar;
typedef DialBar < SmoothProgressDisplay > SmoothDialBar;
#ifndef SMOOTH_PROGRESS_NO_LEGACY_NAMES
// `LCD` is the name used in all examples. Define SMOOTH_PROGRESS_NO_LEGACY_NAMES and use
// SmoothProgressDisplay instead if another library also defines `LCD` (e.g. New LiquidCrystal).
typedef SmoothProgressDisplay LCD;
#endif

#endif // SMOOTH_PROGRESS_H
