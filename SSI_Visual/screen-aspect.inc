#if defined _INC_SSI_VISUAL_SCREEN_ASPECT
    #endinput
#endif
#define _INC_SSI_VISUAL_SCREEN_ASPECT

#include <open.mp>
#include <SSI\hooks>

/**
 * The shape and size of the screen of a player, for textdraws that keep their
 * own shape on any screen.
 *
 * The game stretches the 640x448 canvas of textdraws over the whole screen, so
 * one canvas unit is taller than it is wide by a different amount on 4:3, 16:10
 * and 16:9. A square needs fewer columns than rows on a wide screen:
 *
 *     new const
 *         Float:height = 20.0,
 *         Float:width = GetPlayerColumnsForRows(playerid, height)
 *     ;
 *
 * - The official client is asked for its resolution when it connects, through
 *   client checks, which give back four bits of each byte read. Its width and
 *   height are read as integers and its width as a float, and so are the scale
 *   of the game's font and the scale of the last text it printed. At
 *   connection the font's follows the width over 640 and the height over 448,
 *   which the Widescreen Fix multiplies by its HudHeightScale, so with the fix
 *   it follows the height alone. The last print's adds more bits while it is
 *   the HUD's, which a reconnection may not keep, so it is tried first and
 *   dropped when nothing fits it. The bits leave each size a set of numbers
 *   that share some bits, walked member by member. With the fix, each width is
 *   paired with the heights its aspect allows, and the pair with the most for
 *   it wins: heights that fit the scale 0.8 or 1.0, or else another the fix may
 *   be set to, a usual resolution, an aspect near 16:9 and an even width.
 *   Without the fix, the widths and heights that fit the scales win, or else
 *   the one usual resolution that fits. A size whose rivals all lie within
 *   three pixels is read, any other is guessed, as `GetPlayerScreenSizeSource`
 *   tells. A size, or one given with `SetPlayerScreenSize`, makes the aspect
 *   exact and lets a script lay textdraws out in whole pixels.
 * - Without a size, the aspect comes from `GetPlayerCameraAspectRatio`, which is
 *   the real screen only with the Widescreen Fix. Without it the game reports
 *   1.3333 or 1.7764, its own widescreen option, whatever the screen is. The
 *   client is asked whether it runs the fix. Until it answers, and for other
 *   clients, those two values are taken as the option. A screen that is not
 *   known gives `SCREEN_ASPECT_DEFAULT`.
 * - The client sends `(aspect - 1) * 255` truncated in one byte, so a screen
 *   wider than 2:1 comes back less 256/255. A value between 1.30 and 1.40
 *   other than 4:3 is taken as such a screen.
 */

/**
 * # Header
 */

#if !defined SCREEN_ASPECT_DEFAULT
    #define SCREEN_ASPECT_DEFAULT (16.0 / 9.0)
#endif

#define SCREEN_CANVAS_WIDTH (640.0)
#define SCREEN_CANVAS_HEIGHT (448.0)

#define SCREEN_ASPECT_GAME_NARROW (1.3333)
#define SCREEN_ASPECT_GAME_WIDE (1.7764)
#define SCREEN_ASPECT_SLACK (0.002)
#define SCREEN_ASPECT_WRAPPED_LOW (1.30)
#define SCREEN_ASPECT_WRAPPED_HIGH (1.40)

/**
 * The aspects a size is looked for at, times 255, from a 9:16 screen on its side
 * to three 16:9 screens side by side.
 */
#define SCREEN_ASPECT_STEPS_LEAST (128)
#define SCREEN_ASPECT_STEPS_MOST (1377)

#define SCREEN_CHECK (0x5)
#define SCREEN_CHECK_OFFSETS (64)
#define SCREEN_READ_BYTES (cellbits / charbits)

/**
 * The HUD code multiplies by the float this address points at: the game's own,
 * unless the Widescreen Fix pointed it at one of its own.
 */
#define SCREEN_FIX_ADDRESS (0x589348)
#define SCREEN_FIX_ORIGINAL (0x859524)

#define SCREEN_WIDTH_MIN (320)
#define SCREEN_WIDTH_MAX (7680)
#define SCREEN_HEIGHT_MIN (200)
#define SCREEN_HEIGHT_MAX (4320)

/**
 * The highest bit of the least and the most width.
 */
#define SCREEN_WIDTH_TOP_BIT_LEAST (8)
#define SCREEN_WIDTH_TOP_BIT_MOST (12)

#define SCREEN_FLOAT_MANTISSA (0x007FFFFF)
#define SCREEN_FLOAT_EXPONENT (0x7F800000)
#define SCREEN_FLOAT_MANTISSA_BITS (23)
#define SCREEN_FLOAT_BIAS (127)

/**
 * The 7 bits of a size up to 8191 that no read of an integer shows.
 */
#define SCREEN_SIZE_HIDDEN_BITS (0x1333)

/**
 * The two lowest bits of a size may stay hidden, so sizes this many pixels apart
 * count as one.
 */
#define SCREEN_SIZE_SPREAD (3)

/**
 * The first scales of `gScreenScales`, the fix's default and the game's.
 */
#define SCREEN_SCALES_DEFAULT (2)

/**
 * The scale of the game's font and of the last text it printed, its HUD's, in
 * canvas units, when nothing else has been drawn. The font's height is 1.0.
 */
#define SCREEN_FONT_WIDTH (0.5)
#define SCREEN_PRINT_WIDTH (0.55)
#define SCREEN_PRINT_HEIGHT (1.1)

enum SCREEN_FIX {
    SCREEN_FIX_UNKNOWN,
    SCREEN_FIX_ABSENT,
    SCREEN_FIX_PRESENT
};

enum SCREEN_SIZE {
    SCREEN_SIZE_UNKNOWN,
    SCREEN_SIZE_GUESSED,
    SCREEN_SIZE_READ,
    SCREEN_SIZE_SET
};

static enum SCREEN_READ {
    SCREEN_READ_FIX,
    SCREEN_READ_WIDTH,
    SCREEN_READ_WIDTH_FLOAT,
    SCREEN_READ_HEIGHT,
    SCREEN_READ_FONT_WIDTH,
    SCREEN_READ_FONT_HEIGHT,
    SCREEN_READ_PRINT_WIDTH,
    SCREEN_READ_PRINT_HEIGHT
};

/**
 * The float the HUD code multiplies by, RsGlobal.maximumWidth, a float copy of
 * the width, RsGlobal.maximumHeight, the scale of the game's font and the scale
 * of the last text it printed.
 */
static stock const gScreenReadAddress[SCREEN_READ] = {
    SCREEN_FIX_ADDRESS,
    0xC17044,
    0xC71A70,
    0xC17048,
    0xC71A64,
    0xC71A68,
    0xC71AAC,
    0xC71AB0
};

/**
 * The bits an answer shows of each value: client check 5 keeps 0xCC of each
 * byte, and the lowest byte of a float is zero for the width and hangs on how
 * the game rounds for the scales, so it is not read. Each byte is read on its
 * own, as a read of several comes back as their XOR, which once made the fix's
 * pointer, moved with its module, look like the game's.
 */
static stock const gScreenReadBits[SCREEN_READ] = {
    0xCCCCCCCC,
    0x0000CCCC,
    0xCCCCCC00,
    0x0000CCCC,
    0xCCCCCC00,
    0xCCCCCC00,
    0xCCCCCC00,
    0xCCCCCC00
};

/**
 * What a size must fit besides the integers and the float of the width: any
 * scale, the font's, or the font's and the last print's.
 */
static enum SCREEN_FIT {
    SCREEN_FIT_ANY,
    SCREEN_FIT_FONT,
    SCREEN_FIT_PRINT
};

/**
 * Sorted by width and then height, for a search by halves.
 */
static stock const gScreenUsual[][2] = {
    { 800, 600 }, { 1024, 768 }, { 1152, 864 }, { 1176, 664 }, { 1280, 720 },
    { 1280, 768 }, { 1280, 800 }, { 1280, 960 }, { 1280, 1024 }, { 1360, 768 },
    { 1366, 768 }, { 1400, 1050 }, { 1440, 900 }, { 1440, 1080 }, { 1536, 864 },
    { 1600, 900 }, { 1600, 1024 }, { 1600, 1200 }, { 1680, 1050 }, { 1920, 1080 },
    { 1920, 1200 }, { 1920, 1440 }, { 2048, 1152 }, { 2048, 1536 }, { 2560, 1080 },
    { 2560, 1440 }, { 2560, 1600 }, { 2880, 1800 }, { 3440, 1440 }, { 3840, 1080 },
    { 3840, 1600 }, { 3840, 2160 }, { 3840, 2400 }, { 5120, 1440 }, { 5120, 2160 },
    { 5120, 2880 }, { 7680, 4320 }
};

/**
 * The scales a height over 448 is tried at: the fix's default and the game's,
 * then the others the fix may be set to, the nearest to its default first.
 */
static stock const Float:gScreenScales[] = {
    0.8, 1.0, 0.75, 0.85, 0.7, 0.9, 0.65, 0.95, 0.6, 0.55, 1.05,
    0.5, 1.1, 1.15, 1.2, 1.25, 1.3, 1.35, 1.4, 1.45, 1.5
};

/**
 * The candidates of a walk: how many, the best and its key, and the bounds of
 * all of them.
 */
static enum _:E_SCREEN_PICK {
    E_SCREEN_PICK_COUNT,
    E_SCREEN_PICK_KEY,
    E_SCREEN_PICK_WIDTH,
    E_SCREEN_PICK_HEIGHT,
    E_SCREEN_PICK_LEAST_WIDTH,
    E_SCREEN_PICK_MOST_WIDTH,
    E_SCREEN_PICK_LEAST_HEIGHT,
    E_SCREEN_PICK_MOST_HEIGHT
};

static enum _:E_SCREEN_PLAYER {
    SCREEN_FIX:E_SCREEN_FIX,
    E_SCREEN_OFFSET,
    E_SCREEN_ASKED,
    E_SCREEN_ANSWERED,
    E_SCREEN_ANSWER[SCREEN_READ],
    E_SCREEN_WIDTH,
    E_SCREEN_HEIGHT,
    SCREEN_SIZE:E_SCREEN_SOURCE,
    Float:E_SCREEN_TRIED
};

static
    gScreen[MAX_PLAYERS][E_SCREEN_PLAYER]
;

static stock const
    gScreenEmpty[E_SCREEN_PLAYER]
;

/**
 * # Functions
 */

/**
 * @brief      The aspect of the screen of a player, as width over height.
 *
 * @param      playerid  The player.
 *
 * @return     - the aspect, exact when the size is known
 *             - `SCREEN_ASPECT_DEFAULT` when it is not known
 */
forward Float:GetPlayerScreenAspect(playerid);

/**
 * @brief      Whether the shape of the screen of a player is known, from its
 *             size or from the Widescreen Fix.
 *
 * @param      playerid  The player.
 *
 * @return     - `true` it is known
 *             - `false` `GetPlayerScreenAspect` gives `SCREEN_ASPECT_DEFAULT`
 */
forward bool:IsPlayerScreenAspectKnown(playerid);

/**
 * @brief      How many canvas columns are as long on the screen of a player as
 *             a number of canvas rows.
 *
 * @param      playerid  The player.
 * @param      rows      The length in rows.
 *
 * @return     The length in columns.
 */
forward Float:GetPlayerColumnsForRows(playerid, Float:rows);

/**
 * @brief      How many canvas columns are as long on a screen of an aspect as a
 *             number of canvas rows, for an aspect read once and used many
 *             times.
 *
 * @param      rows    The length in rows.
 * @param      aspect  The aspect, as width over height.
 *
 * @return     The length in columns.
 */
forward Float:GetColumnsForRows(Float:rows, Float:aspect);

/**
 * @brief      Whether the game of a player runs the Widescreen Fix.
 *
 * @param      playerid  The player.
 *
 * @return     - `SCREEN_FIX_PRESENT` or `SCREEN_FIX_ABSENT`, as it answered
 *             - `SCREEN_FIX_UNKNOWN` until it answers, and for clients that
 *               are not the official one
 */
forward SCREEN_FIX:GetPlayerWidescreenFix(playerid);

/**
 * @brief      The resolution of the game of a player, in pixels.
 *
 * @param      playerid  The player.
 * @param      width     The width.
 * @param      height    The height.
 *
 * @return     - `true` it is known, or guessed as `GetPlayerScreenSizeSource`
 *               tells
 *             - `false` when:
 *                 + the player is not connected
 *                 + the client did not answer, or is not the official one
 *                 + its answers fit no size, or too many to guess one
 */
forward bool:GetPlayerScreenSize(playerid, &width = 0, &height = 0);

/**
 * @brief      Where the resolution of the game of a player came from.
 *
 * @param      playerid  The player.
 *
 * @return     - `SCREEN_SIZE_READ` from the answers of its client, within three
 *               pixels
 *             - `SCREEN_SIZE_GUESSED` the likeliest of sizes far apart that
 *               fit its answers, so a script may ask the player
 *             - `SCREEN_SIZE_SET` with `SetPlayerScreenSize`
 *             - `SCREEN_SIZE_UNKNOWN` when it is not known
 */
forward SCREEN_SIZE:GetPlayerScreenSizeSource(playerid);

/**
 * @brief      The usual resolutions that fit the answers of the client of a
 *             player, for a script to offer the player when the size is not
 *             known or guessed.
 *
 * @param      playerid  The player.
 * @param      widths    The widths, in pixels.
 * @param      heights   The heights, in pixels.
 * @param      size      The most to give.
 *
 * @return     How many were given, none until the client answered.
 */
forward GetPlayerUsualScreenSizes(playerid, widths[], heights[], size = sizeof (widths));

/**
 * @brief      Tell the resolution of the game of a player, as a script asks
 *             them when `GetPlayerScreenSize` does not know it.
 *
 * @param      playerid  The player.
 * @param      width     The width, in pixels.
 * @param      height    The height, in pixels.
 *
 * @return     - `true` it was set
 *             - `false` when:
 *                 + the player is not connected
 *                 + the size is out of range
 *                 + the client answered, and its answers rule the size out
 */
forward bool:SetPlayerScreenSize(playerid, width, height);

/**
 * # Events
 */

/**
 * @brief      The game of a player answered whether it runs the Widescreen Fix,
 *             so its screen may be known from now on.
 *
 * The return value is not used.
 *
 * @param      playerid  The player.
 * @param      fix       `SCREEN_FIX_PRESENT` or `SCREEN_FIX_ABSENT`.
 */
event OnPlayerWidescreenFixChecked(playerid, SCREEN_FIX:fix);

/**
 * @brief      The resolution of the game of a player became known, read from
 *             its answers, guessed or set, as `GetPlayerScreenSizeSource`
 *             tells.
 *
 * The return value is not used.
 *
 * @param      playerid  The player.
 * @param      width     The width, in pixels.
 * @param      height    The height, in pixels.
 */
event OnPlayerScreenSizeFound(playerid, width, height);

/**
 * # Internal
 */

static stock bool:IsReportedAspectRealInternal(playerid, Float:reported) {
    if (reported < 1.0) {
        return false;
    }

    switch (gScreen[playerid][E_SCREEN_FIX]) {
        case SCREEN_FIX_PRESENT: {
            return true;
        }
        case SCREEN_FIX_ABSENT: {
            return false;
        }
        default: {}
    }

    if (floatabs(reported - SCREEN_ASPECT_GAME_NARROW) < SCREEN_ASPECT_SLACK) {
        return false;
    }

    return floatabs(reported - SCREEN_ASPECT_GAME_WIDE) >= SCREEN_ASPECT_SLACK;
}

static stock bool:HasAnswersInternal(playerid) {
    return gScreen[playerid][E_SCREEN_ASKED] != 0 && gScreen[playerid][E_SCREEN_ANSWERED] == gScreen[playerid][E_SCREEN_ASKED];
}

static stock bool:FitsAnswerInternal(playerid, SCREEN_READ:read, value) {
    return (value & gScreenReadBits[read]) == gScreen[playerid][E_SCREEN_ANSWER][read];
}

static stock bool:FitsWidthInternal(playerid, width) {
    if (!(SCREEN_WIDTH_MIN <= width <= SCREEN_WIDTH_MAX)) {
        return false;
    }

    if (!FitsAnswerInternal(playerid, SCREEN_READ_WIDTH, width)) {
        return false;
    }

    return FitsAnswerInternal(playerid, SCREEN_READ_WIDTH_FLOAT, _:float(width));
}

static stock bool:FitsHeightInternal(playerid, height) {
    if (!(SCREEN_HEIGHT_MIN <= height <= SCREEN_HEIGHT_MAX)) {
        return false;
    }

    return FitsAnswerInternal(playerid, SCREEN_READ_HEIGHT, height);
}

/**
 * The game multiplies a width by its float of 1 / 640 and a height by its float
 * of 1 / 448, which the fix multiplies by its scale, before the scale of a text,
 * so the floats are made in that order and come out bit for bit.
 */
static stock bool:FitsColumnInternal(playerid, width, SCREEN_FIT:fit) {
    new const
        Float:column = float(width) * (1.0 / SCREEN_CANVAS_WIDTH)
    ;

    if (!FitsAnswerInternal(playerid, SCREEN_READ_FONT_WIDTH, _:(column * SCREEN_FONT_WIDTH))) {
        return false;
    }

    return fit != SCREEN_FIT_PRINT || FitsAnswerInternal(playerid, SCREEN_READ_PRINT_WIDTH, _:(column * SCREEN_PRINT_WIDTH));
}

static stock bool:FitsRowInternal(playerid, height, Float:scale, SCREEN_FIT:fit) {
    new const
        Float:row = float(height) * (scale * (1.0 / SCREEN_CANVAS_HEIGHT))
    ;

    if (!FitsAnswerInternal(playerid, SCREEN_READ_FONT_HEIGHT, _:row)) {
        return false;
    }

    return fit != SCREEN_FIT_PRINT || FitsAnswerInternal(playerid, SCREEN_READ_PRINT_HEIGHT, _:(row * SCREEN_PRINT_HEIGHT));
}

/**
 * The client truncates `(aspect - 1) * 255` towards zero, so a wide screen lies
 * between `steps` and `steps + 1` and a tall one between `steps - 1` and
 * `steps`, each wrapped by 256.
 */
static stock bool:FitsAspectInternal(width, height, steps) {
    new const
        least = (width >= height) ? steps : steps - 1
    ;

    return (255 * width + (257 - least) * height) % (256 * height) <= height;
}

/**
 * The least number from `from` up whose bits outside `free` are those of
 * `value`. The gap to `from` loses the bits `free` does not hold, spilled into
 * every lower bit, and the next combination of the free bits follows it.
 */
static stock NextMemberInternal(value, free, from) {
    if (from <= value) {
        return value;
    }

    new const
        gap = from - value - 1
    ;

    new
        spill = gap & ~free
    ;

    spill |= spill >>> 1;
    spill |= spill >>> 2;
    spill |= spill >>> 4;
    spill |= spill >>> 8;
    spill |= spill >>> 16;

    new const
        below = (gap & ~spill) | (free & (spill >>> 1)),
        next = ((below | ~free) + 1) & free
    ;

    return (next == 0) ? cellmax : value | next;
}

/**
 * The least width from `from` up that fits the answers. A float holds a width
 * shifted by its highest bit, so for each highest bit the float shows some of
 * the bits the integer hides, and the width is a member of the numbers sharing
 * all the bits both show.
 */
static stock NextWidthInternal(playerid, from) {
    new const
        whole = gScreen[playerid][E_SCREEN_ANSWER][SCREEN_READ_WIDTH],
        fraction = gScreen[playerid][E_SCREEN_ANSWER][SCREEN_READ_WIDTH_FLOAT],
        wholeBits = gScreenReadBits[SCREEN_READ_WIDTH],
        mantissaBits = gScreenReadBits[SCREEN_READ_WIDTH_FLOAT] & SCREEN_FLOAT_MANTISSA,
        exponentBits = gScreenReadBits[SCREEN_READ_WIDTH_FLOAT] & SCREEN_FLOAT_EXPONENT
    ;

    for (new top = SCREEN_WIDTH_TOP_BIT_LEAST; top <= SCREEN_WIDTH_TOP_BIT_MOST; ++top) {
        if (from >= 2 << top) {
            continue;
        }

        new const
            leading = 1 << top,
            below = leading - 1,
            shift = SCREEN_FLOAT_MANTISSA_BITS - top,
            shown = (mantissaBits >>> shift) & below,
            bits = ((fraction & mantissaBits) >>> shift) & below
        ;

        if ((fraction & exponentBits) != (((top + SCREEN_FLOAT_BIAS) << SCREEN_FLOAT_MANTISSA_BITS) & exponentBits)) {
            continue;
        }

        if ((fraction & mantissaBits & ((1 << shift) - 1)) != 0) {
            continue;
        }

        if ((whole & shown) != (bits & wholeBits)) {
            continue;
        }

        if ((whole & ~below) != (leading & wholeBits)) {
            continue;
        }

        new const
            width = NextMemberInternal((whole & below) | bits | leading, SCREEN_SIZE_HIDDEN_BITS & ~shown & below, from)
        ;

        if (width < leading << 1 && width <= SCREEN_WIDTH_MAX) {
            return width;
        }
    }

    return cellmax;
}

static stock NextHeightInternal(playerid, from) {
    new const
        shown = gScreen[playerid][E_SCREEN_ANSWER][SCREEN_READ_HEIGHT],
        height = NextMemberInternal(shown, SCREEN_SIZE_HIDDEN_BITS, (from > SCREEN_HEIGHT_MIN) ? from : SCREEN_HEIGHT_MIN)
    ;

    return (height <= SCREEN_HEIGHT_MAX) ? height : cellmax;
}

static stock bool:IsUsualSizeInternal(width, height) {
    new
        low,
        high = sizeof (gScreenUsual)
    ;

    while (low != high) {
        new const
            middle = (low + high) >>> 1
        ;

        if (gScreenUsual[middle][0] < width || (gScreenUsual[middle][0] == width && gScreenUsual[middle][1] < height)) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }

    return low != sizeof (gScreenUsual) && gScreenUsual[low][0] == width && gScreenUsual[low][1] == height;
}

/**
 * Pairs every width that fits the answers, in ascending order, with the heights
 * its aspect allows, in the tall band `steps - 2` and then each wide band
 * `steps + 255 + 256 * n`, and keeps the pair with the highest key, the widest
 * and then tallest of equal ones. Each height is tried at the first `scales`
 * scales as `fit` asks, by the font's alone for `SCREEN_FIT_ANY`, and one that
 * fits none counts only with `SCREEN_FIT_ANY`. The key holds, from its highest
 * bit: a scale of 0.8 or 1.0, a usual resolution, the place of the scale in
 * `gScreenScales`, the nearness of the band to 16:9 and an even width.
 */
static stock bool:PickSizeInternal(playerid, steps, scales, SCREEN_FIT:fit, pick[E_SCREEN_PICK]) {
    for (new width = NextWidthInternal(playerid, SCREEN_WIDTH_MIN); width != cellmax; width = NextWidthInternal(playerid, width + 1)) {
        for (new least = steps - 2; least <= SCREEN_ASPECT_STEPS_MOST; least += (least < steps) ? 257 : 256) {
            if (least + 1 < SCREEN_ASPECT_STEPS_LEAST) {
                continue;
            }

            new const
                first = (255 * width + least) / (least + 1),
                last = 255 * width / least,
                offset = 9 * (2 * least + 1) - 16 * 510,
                distance = (offset < 0) ? -offset : offset
            ;

            for (new height = NextHeightInternal(playerid, first); height <= last; height = NextHeightInternal(playerid, height + 1)) {
                new
                    scale
                ;

                while (scale != scales && !FitsRowInternal(playerid, height, gScreenScales[scale], fit)) {
                    ++scale;
                }

                if (scale == scales && fit != SCREEN_FIT_ANY) {
                    continue;
                }

                new const
                    key = ((scale < SCREEN_SCALES_DEFAULT) ? 1 << 23 : 0) |
                        (IsUsualSizeInternal(width, height) ? 1 << 22 : 0) |
                        ((31 - scale) << 16) |
                        ((32767 - distance) << 1) |
                        ((width % 2 == 0) ? 1 : 0)
                ;

                if (pick[E_SCREEN_PICK_COUNT] == 0) {
                    pick[E_SCREEN_PICK_KEY] = -1;
                    pick[E_SCREEN_PICK_LEAST_WIDTH] = width;
                    pick[E_SCREEN_PICK_LEAST_HEIGHT] = height;
                    pick[E_SCREEN_PICK_MOST_HEIGHT] = height;
                }

                pick[E_SCREEN_PICK_COUNT] += 1;
                pick[E_SCREEN_PICK_MOST_WIDTH] = width;

                if (height < pick[E_SCREEN_PICK_LEAST_HEIGHT]) {
                    pick[E_SCREEN_PICK_LEAST_HEIGHT] = height;
                }

                if (height > pick[E_SCREEN_PICK_MOST_HEIGHT]) {
                    pick[E_SCREEN_PICK_MOST_HEIGHT] = height;
                }

                if (key < pick[E_SCREEN_PICK_KEY]) {
                    continue;
                }

                if (key == pick[E_SCREEN_PICK_KEY] && width == pick[E_SCREEN_PICK_WIDTH] && height < pick[E_SCREEN_PICK_HEIGHT]) {
                    continue;
                }

                pick[E_SCREEN_PICK_KEY] = key;
                pick[E_SCREEN_PICK_WIDTH] = width;
                pick[E_SCREEN_PICK_HEIGHT] = height;
            }
        }
    }

    return pick[E_SCREEN_PICK_COUNT] != 0;
}

static stock FoundInternal(playerid, width, height, SCREEN_SIZE:source) {
    gScreen[playerid][E_SCREEN_WIDTH] = width;
    gScreen[playerid][E_SCREEN_HEIGHT] = height;
    gScreen[playerid][E_SCREEN_SOURCE] = source;

    call OnPlayerScreenSizeFound(playerid, width, height);
}

/**
 * Without the fix, the size is read when the widths and the heights that fit as
 * `fit` asks lie within the spread.
 */
static stock bool:ReadSizeInternal(playerid, SCREEN_FIT:fit) {
    new
        leastWidth = cellmax,
        mostWidth,
        leastHeight = cellmax,
        mostHeight
    ;

    for (new width = NextWidthInternal(playerid, SCREEN_WIDTH_MIN); width != cellmax; width = NextWidthInternal(playerid, width + 1)) {
        if (!FitsColumnInternal(playerid, width, fit)) {
            continue;
        }

        leastWidth = (leastWidth == cellmax) ? width : leastWidth;
        mostWidth = width;
    }

    for (new height = NextHeightInternal(playerid, SCREEN_HEIGHT_MIN); height != cellmax; height = NextHeightInternal(playerid, height + 1)) {
        if (!FitsRowInternal(playerid, height, 1.0, fit)) {
            continue;
        }

        leastHeight = (leastHeight == cellmax) ? height : leastHeight;
        mostHeight = height;
    }

    new const
        spread = max(
            (leastWidth == cellmax) ? cellmax : mostWidth - leastWidth,
            (leastHeight == cellmax) ? cellmax : mostHeight - leastHeight
        )
    ;

    if (spread > SCREEN_SIZE_SPREAD) {
        return false;
    }

    FoundInternal(playerid, mostWidth, mostHeight, SCREEN_SIZE_READ);

    return true;
}

/**
 * Each search fits the last print first and then the font alone. With the fix,
 * the best pair at the scale 0.8 or 1.0 wins, or else the best at another
 * scale, or else at any, read when all the candidates lie within the spread.
 * Without the fix, the size is read, or else guessed when one usual resolution
 * fits.
 */
static stock FindSizeInternal(playerid) {
    new const
        SCREEN_FIX:fix = gScreen[playerid][E_SCREEN_FIX],
        Float:reported = GetPlayerCameraAspectRatio(playerid)
    ;

    if (fix == SCREEN_FIX_UNKNOWN) {
        return;
    }

    if (fix == SCREEN_FIX_PRESENT) {
        if (reported < 1.0) {
            return;
        }

        new
            pick[E_SCREEN_PICK]
        ;

        new const
            steps = floatround((reported - 1.0) * 255.0)
        ;

        gScreen[playerid][E_SCREEN_TRIED] = reported;

        if (
            !PickSizeInternal(playerid, steps, SCREEN_SCALES_DEFAULT, SCREEN_FIT_PRINT, pick) &&
            !PickSizeInternal(playerid, steps, sizeof (gScreenScales), SCREEN_FIT_PRINT, pick) &&
            !PickSizeInternal(playerid, steps, SCREEN_SCALES_DEFAULT, SCREEN_FIT_FONT, pick) &&
            !PickSizeInternal(playerid, steps, sizeof (gScreenScales), SCREEN_FIT_FONT, pick)
        ) {
            PickSizeInternal(playerid, steps, sizeof (gScreenScales), SCREEN_FIT_ANY, pick);
        }

        if (pick[E_SCREEN_PICK_COUNT] == 0) {
            return;
        }

        new const
            spread = max(
                pick[E_SCREEN_PICK_MOST_WIDTH] - pick[E_SCREEN_PICK_LEAST_WIDTH],
                pick[E_SCREEN_PICK_MOST_HEIGHT] - pick[E_SCREEN_PICK_LEAST_HEIGHT]
            )
        ;

        FoundInternal(
            playerid,
            pick[E_SCREEN_PICK_WIDTH],
            pick[E_SCREEN_PICK_HEIGHT],
            (spread > SCREEN_SIZE_SPREAD) ? SCREEN_SIZE_GUESSED : SCREEN_SIZE_READ
        );

        return;
    }

    if (ReadSizeInternal(playerid, SCREEN_FIT_PRINT) || ReadSizeInternal(playerid, SCREEN_FIT_FONT)) {
        return;
    }

    new
        usualWidths[2],
        usualHeights[2]
    ;

    if (GetPlayerUsualScreenSizes(playerid, usualWidths, usualHeights) == 1) {
        FoundInternal(playerid, usualWidths[0], usualHeights[0], SCREEN_SIZE_GUESSED);
    }
}

/**
 * # External
 */

stock Float:GetPlayerScreenAspect(playerid) {
    new
        width,
        height
    ;

    if (GetPlayerScreenSize(playerid, width, height)) {
        return float(width) / float(height);
    }

    new const
        Float:reported = GetPlayerCameraAspectRatio(playerid)
    ;

    if (!IsReportedAspectRealInternal(playerid, reported)) {
        return SCREEN_ASPECT_DEFAULT;
    }

    if (SCREEN_ASPECT_WRAPPED_LOW < reported < SCREEN_ASPECT_WRAPPED_HIGH && floatabs(reported - SCREEN_ASPECT_GAME_NARROW) > SCREEN_ASPECT_SLACK) {
        return reported + 256.0 / 255.0;
    }

    return reported;
}

stock bool:IsPlayerScreenAspectKnown(playerid) {
    return GetPlayerScreenSize(playerid) || IsReportedAspectRealInternal(playerid, GetPlayerCameraAspectRatio(playerid));
}

stock Float:GetPlayerColumnsForRows(playerid, Float:rows) {
    return GetColumnsForRows(rows, GetPlayerScreenAspect(playerid));
}

stock Float:GetColumnsForRows(Float:rows, Float:aspect) {
    return rows * SCREEN_CANVAS_WIDTH / (SCREEN_CANVAS_HEIGHT * aspect);
}

stock SCREEN_FIX:GetPlayerWidescreenFix(playerid) {
    if (!IsPlayerConnected(playerid)) {
        return SCREEN_FIX_UNKNOWN;
    }

    return gScreen[playerid][E_SCREEN_FIX];
}

stock bool:GetPlayerScreenSize(playerid, &width = 0, &height = 0) {
    if (!IsPlayerConnected(playerid)) {
        return false;
    }

    if (gScreen[playerid][E_SCREEN_WIDTH] == 0 && gScreen[playerid][E_SCREEN_FIX] == SCREEN_FIX_PRESENT && HasAnswersInternal(playerid)) {
        new const
            Float:reported = GetPlayerCameraAspectRatio(playerid)
        ;

        if (reported >= 1.0 && reported != gScreen[playerid][E_SCREEN_TRIED]) {
            FindSizeInternal(playerid);
        }
    }

    if (gScreen[playerid][E_SCREEN_WIDTH] == 0) {
        return false;
    }

    width = gScreen[playerid][E_SCREEN_WIDTH];
    height = gScreen[playerid][E_SCREEN_HEIGHT];

    return true;
}

stock SCREEN_SIZE:GetPlayerScreenSizeSource(playerid) {
    if (!GetPlayerScreenSize(playerid)) {
        return SCREEN_SIZE_UNKNOWN;
    }

    return gScreen[playerid][E_SCREEN_SOURCE];
}

stock GetPlayerUsualScreenSizes(playerid, widths[], heights[], size = sizeof (widths)) {
    if (!IsPlayerConnected(playerid)) {
        return 0;
    }

    if (!HasAnswersInternal(playerid)) {
        return 0;
    }

    new const
        SCREEN_FIX:fix = gScreen[playerid][E_SCREEN_FIX],
        Float:reported = GetPlayerCameraAspectRatio(playerid),
        steps = floatround((reported - 1.0) * 255.0)
    ;

    if (fix == SCREEN_FIX_UNKNOWN) {
        return 0;
    }

    new
        count
    ;

    for (new i; i != sizeof (gScreenUsual) && count != size; ++i) {
        new const
            width = gScreenUsual[i][0],
            height = gScreenUsual[i][1]
        ;

        if (!FitsWidthInternal(playerid, width)) {
            continue;
        }

        if (!FitsHeightInternal(playerid, height)) {
            continue;
        }

        if (fix == SCREEN_FIX_ABSENT && !FitsColumnInternal(playerid, width, SCREEN_FIT_FONT)) {
            continue;
        }

        if (fix == SCREEN_FIX_ABSENT && !FitsRowInternal(playerid, height, 1.0, SCREEN_FIT_FONT)) {
            continue;
        }

        if (fix == SCREEN_FIX_PRESENT && reported >= 1.0 && !FitsAspectInternal(width, height, steps)) {
            continue;
        }

        widths[count] = width;
        heights[count++] = height;
    }

    return count;
}

stock bool:SetPlayerScreenSize(playerid, width, height) {
    if (!IsPlayerConnected(playerid)) {
        return false;
    }

    if (!(SCREEN_WIDTH_MIN <= width <= SCREEN_WIDTH_MAX)) {
        return false;
    }

    if (!(SCREEN_HEIGHT_MIN <= height <= SCREEN_HEIGHT_MAX)) {
        return false;
    }

    if (HasAnswersInternal(playerid) && !FitsWidthInternal(playerid, width)) {
        return false;
    }

    if (HasAnswersInternal(playerid) && !FitsHeightInternal(playerid, height)) {
        return false;
    }

    FoundInternal(playerid, width, height, SCREEN_SIZE_SET);

    return true;
}

/**
 * # Calls
 */

hook OnPlayerConnect(playerid) {
    gScreen[playerid] = gScreenEmpty;

    if (IsPlayerNPC(playerid)) {
        return 1;
    }

    if (!IsPlayerUsingOfficialClient(playerid)) {
        return 1;
    }

    new const
        offset = (random(SCREEN_CHECK_OFFSETS) + 1) * 4
    ;

    gScreen[playerid][E_SCREEN_OFFSET] = offset;

    for (new SCREEN_READ:read; read != SCREEN_READ; ++read) {
        for (new i; i != SCREEN_READ_BYTES; ++i) {
            if (!(gScreenReadBits[read] & (0xFF << (i * charbits)))) {
                continue;
            }

            SendClientCheck(playerid, SCREEN_CHECK, gScreenReadAddress[read] + i - offset, offset, 1);
            gScreen[playerid][E_SCREEN_ASKED] |= 1 << (_:read * SCREEN_READ_BYTES + i);
        }
    }

    return 1;
}

hook OnClientCheckResponse(playerid, actionid, memaddr, retndata) {
    if (actionid != SCREEN_CHECK) {
        return 1;
    }

    if (gScreen[playerid][E_SCREEN_OFFSET] == 0) {
        return 1;
    }

    new const
        address = memaddr + gScreen[playerid][E_SCREEN_OFFSET]
    ;

    for (new SCREEN_READ:read; read != SCREEN_READ; ++read) {
        new const
            byte = address - gScreenReadAddress[read]
        ;

        if (!(0 <= byte < SCREEN_READ_BYTES)) {
            continue;
        }

        new const
            bit = 1 << (_:read * SCREEN_READ_BYTES + byte)
        ;

        if (gScreen[playerid][E_SCREEN_ANSWERED] & bit) {
            return 1;
        }

        gScreen[playerid][E_SCREEN_ANSWER][read] |= retndata << (byte * charbits);
        gScreen[playerid][E_SCREEN_ANSWERED] |= bit;

        new const
            bytes = gScreen[playerid][E_SCREEN_ASKED] & (((1 << SCREEN_READ_BYTES) - 1) << (_:read * SCREEN_READ_BYTES))
        ;

        if (read == SCREEN_READ_FIX && (gScreen[playerid][E_SCREEN_ANSWERED] & bytes) == bytes) {
            new const
                SCREEN_FIX:fix = gScreen[playerid][E_SCREEN_ANSWER][read] == (SCREEN_FIX_ORIGINAL & gScreenReadBits[read]) ? SCREEN_FIX_ABSENT : SCREEN_FIX_PRESENT
            ;

            gScreen[playerid][E_SCREEN_FIX] = fix;

            call OnPlayerWidescreenFixChecked(playerid, fix);
        }

        if (HasAnswersInternal(playerid)) {
            FindSizeInternal(playerid);
        }

        return 1;
    }

    return 1;
}
