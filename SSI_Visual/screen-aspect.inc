#if defined _INC_SSI_VISUAL_SCREEN_ASPECT
    #endinput
#endif
#define _INC_SSI_VISUAL_SCREEN_ASPECT

#include <open.mp>
#include <SSI\collection>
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
 *   client checks, which show four bits of each byte read. Of the sizes that fit
 *   what it answered a usual one comes first. `GetPlayerScreenSizeSource` tells a
 *   size that was read from one that was guessed among others. A size, or one
 *   given with `SetPlayerScreenSize`, makes the aspect exact and lets a script
 *   lay textdraws out in whole pixels.
 * - Without a size, the aspect comes from `GetPlayerCameraAspectRatio`, which is
 *   the real screen only with the Widescreen Fix. Without it the game reports
 *   1.3333 or 1.7764, its own widescreen option, whatever the screen is. The
 *   client is asked whether it runs the fix. Until it answers, and for other
 *   clients, those two values are taken as the option. A screen that is not
 *   known gives `SCREEN_ASPECT_DEFAULT`.
 * - The client sends `(aspect - 1) * 255` truncated towards zero in one byte, so
 *   a screen wider than 2:1 comes back less 256/255. A value between 1.30 and
 *   1.40 other than 4:3 is taken as such a screen.
 * - A screen that changes in game is followed at once. Every
 *   `SCREEN_WATCH_INTERVAL` milliseconds the official client is asked for the XOR
 *   of several bytes, one check that comes back different when the size is, and
 *   only then for each byte. A game that stops while its screen changes finds the
 *   question waiting and answers it in the first frame it draws.
 * - Without the fix the new size comes from where the game drew its radar and, in
 *   a window, from its camera. While neither tells it, as with a mod that moves the
 *   radar, the most common size that fits is guessed.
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

#if !defined SCREEN_WATCH_INTERVAL
    #define SCREEN_WATCH_INTERVAL (100)
#endif

/**
 * A game that takes half a second to answer is stopped, most of the time in its
 * menu, and finds the question for every byte waiting when it comes back.
 */
#define SCREEN_STOPPED_ROUNDS (500 / SCREEN_WATCH_INTERVAL + 1)

#define SCREEN_CHECK (0x5)
#define SCREEN_CHECK_BITS (0xCC)
#define SCREEN_READ_BYTES (cellbits / charbits)

/**
 * An answer tells the address less the offset. Each question takes the next
 * offset, so a late answer to the last one lands on nothing, and the watch takes
 * none. The step passes over the width and the height, two cells side by side.
 */
#define SCREEN_CHECK_OFFSET_STEP (8)
#define SCREEN_CHECK_OFFSET_MAX (256)

/**
 * The HUD code multiplies by the float this address points at: the game's own,
 * unless the Widescreen Fix pointed it at one of its own.
 */
#define SCREEN_FIX_ADDRESS (0x589348)
#define SCREEN_FIX_ORIGINAL (0x859524)

/**
 * The HudHeightScale the fix comes with.
 */
#define SCREEN_FIX_SCALE (0.8)

#define SCREEN_WIDTH_MIN (320)
#define SCREEN_WIDTH_MAX (7680)
#define SCREEN_HEIGHT_MIN (200)
#define SCREEN_HEIGHT_MAX (4320)

/**
 * The 7 bits of a size up to 8191 that no read of an integer shows, and how many
 * sizes differ only in them.
 */
#define SCREEN_SIZE_HIDDEN_BITS (0x1333)
#define SCREEN_SIZE_RIVALS (128)

/**
 * The two lowest bits of a size may stay hidden, so sizes this many pixels apart
 * count as one.
 */
#define SCREEN_SIZE_SPREAD (3)

/**
 * The scale of the game's font and of the last text it printed, its HUD's, in
 * canvas units, when nothing else has been drawn. The font's height is 1.0.
 *
 * The game multiplies the width by its float of 1 / 640 and the height by its
 * float of 1 / 448, which the fix multiplies by its HudHeightScale, and only
 * then by the scale of a text. Floats made in that order come out bit for bit.
 */
#define SCREEN_FONT_WIDTH (0.5)
#define SCREEN_PRINT_WIDTH (0.55)
#define SCREEN_PRINT_HEIGHT (1.1)

/**
 * Where the game draws its radar, in canvas units, and what SA-MP makes of it on a
 * wide screen while its `/hudscalefix` is on, both scales taken from the height.
 */
#define SCREEN_RADAR_LEFT (40.0)
#define SCREEN_RADAR_BOTTOM (104.0)
#define SCREEN_RADAR_WIDTH (94.0)
#define SCREEN_RADAR_HEIGHT (76.0)
#define SCREEN_RADAR_WIDE_ASPECT (1.6)
#define SCREEN_RADAR_WIDE_COLUMN (0.00222)
#define SCREEN_RADAR_WIDE_ROW (0.00242)
#define SCREEN_RADAR_WIDE_WIDTH (96.0)
#define SCREEN_RADAR_WIDE_HEIGHT (82.0)

/**
 * The tangent of half of the 70 degrees the camera sees of a player on foot, and
 * the aspects it takes from the options of the game outside a window: 4:3, 16:9
 * and, with the bands of a cutscene, 5:4.
 */
#define SCREEN_LENS (0.70020753)
#define SCREEN_LENS_NARROW (4.0 / 3.0)
#define SCREEN_LENS_WIDE (16.0 / 9.0)
#define SCREEN_LENS_BANDS (5.0 / 4.0)

#define ScreenWatched:SSI@tag _:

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

/**
 * In the order they are asked: all but the last three at connection, and when the
 * screen changes from the aspect to the height with the fix, or from the width on
 * without it.
 */
static enum SCREEN_READ {
    SCREEN_READ_FIX,
    SCREEN_READ_FONT_WIDTH,
    SCREEN_READ_FONT_HEIGHT,
    SCREEN_READ_PRINT_WIDTH,
    SCREEN_READ_PRINT_HEIGHT,
    SCREEN_READ_ASPECT,
    SCREEN_READ_WIDTH,
    SCREEN_READ_HEIGHT,
    SCREEN_READ_RADAR_X,
    SCREEN_READ_RADAR_Y,
    SCREEN_READ_LENS
};

/**
 * What a size must fit besides its integers and, with the fix, the aspect:
 * nothing, the font's scale, the font's and the last print's, the radar, or the
 * radar and the camera. The most is tried first, then the one before it and, after
 * the radar, nothing: the last print may be a text of an earlier connection, and
 * the camera follows only a window. The scales are read only at connection, as any
 * text on the screen spoils them.
 */
static enum SCREEN_FIT {
    SCREEN_FIT_NONE,
    SCREEN_FIT_ANY,
    SCREEN_FIT_FONT,
    SCREEN_FIT_PRINT,
    SCREEN_FIT_RADAR,
    SCREEN_FIT_LENS
};

static enum _:E_SCREEN_PLAYER {
    SCREEN_FIX:E_SCREEN_FIX,
    E_SCREEN_OFFSET,
    E_SCREEN_PENDING,
    E_SCREEN_MISSING[SCREEN_READ],
    E_SCREEN_ANSWER[SCREEN_READ],
    bool:E_SCREEN_ANSWERED,
    SCREEN_FIT:E_SCREEN_FIT,
    E_SCREEN_WIDTH,
    E_SCREEN_HEIGHT,
    SCREEN_SIZE:E_SCREEN_SOURCE,
    Float:E_SCREEN_REPORTED,
    E_SCREEN_ROUND,
    E_SCREEN_WAITED
};

static enum _:E_SCREEN_WATCH {
    SCREEN_FIX:E_SCREEN_WATCH_FIX,
    SCREEN_READ:E_SCREEN_WATCH_READ,
    E_SCREEN_WATCH_FIRST,
    E_SCREEN_WATCH_BYTES
};

static
    gScreen[MAX_PLAYERS][E_SCREEN_PLAYER],
    gScreenTimer
;

static
    Collection:ScreenWatched<MAX_PLAYERS>
;

/**
 * The float the HUD code multiplies by, the scale of the game's font and of the
 * last text it printed, CDraw::ms_fAspectRatio, RsGlobal.maximumWidth and
 * maximumHeight, the last vertex of the mask of the radar, its middle and its
 * bottom, and the height the camera projects. All of them follow a window that is
 * resized.
 */
static stock const gScreenReadAddress[SCREEN_READ] = {
    SCREEN_FIX_ADDRESS,
    0xC71A64,
    0xC71A68,
    0xC71AAC,
    0xC71AB0,
    0xC3EFA4,
    0xC17044,
    0xC17048,
    0xC8052C,
    0xC80530,
    0x8E246C
};

/**
 * The bits an answer shows of each value. Client check 5 keeps 0xCC of each
 * byte, and a read of several comes back as their XOR, so each byte is read on
 * its own.
 */
static stock const gScreenReadBits[SCREEN_READ] = {
    0xCCCCCCCC,
    0xCCCCCCCC,
    0xCCCCCCCC,
    0xCCCCCCCC,
    0xCCCCCCCC,
    0xCCCCCCCC,
    0x0000CCCC,
    0x0000CCCC,
    0xCCCCCCCC,
    0xCCCCCCCC,
    0xCCCCCCCC
};

/**
 * The bytes each round of the watch reads, those of two values side by side
 * following one another, and the clients it is for, `SCREEN_FIX_UNKNOWN` being all.
 * Two bytes that change alike cancel out in an XOR, but no change of the integers
 * gets past all of these, and no change between usual sizes past the radar's. The
 * rounds start over after every byte was asked for, as a game that comes back from
 * its menu answers before it draws its radar again.
 */
static stock const gScreenWatch[][E_SCREEN_WATCH] = {
    { SCREEN_FIX_PRESENT, SCREEN_READ_ASPECT, 0, 4 },
    { SCREEN_FIX_ABSENT, SCREEN_READ_RADAR_X, 2, 6 },
    { SCREEN_FIX_UNKNOWN, SCREEN_READ_WIDTH, 0, 5 },
    { SCREEN_FIX_UNKNOWN, SCREEN_READ_WIDTH, 1, 5 },
    { SCREEN_FIX_UNKNOWN, SCREEN_READ_WIDTH, 0, 6 },
    { SCREEN_FIX_UNKNOWN, SCREEN_READ_HEIGHT, 0, 1 }
};

/**
 * The most common first, so the first that fits is the likeliest.
 */
static stock const gScreenUsual[][2] = {
    { 1920, 1080 }, { 1366, 768 }, { 2560, 1440 }, { 1280, 720 }, { 1600, 900 },
    { 1024, 768 }, { 1440, 900 }, { 1280, 1024 }, { 1680, 1050 }, { 1360, 768 },
    { 800, 600 }, { 3840, 2160 }, { 1920, 1200 }, { 2560, 1600 }, { 3440, 1440 },
    { 2560, 1080 }, { 1280, 800 }, { 1536, 864 }, { 1280, 768 }, { 1440, 1080 },
    { 1280, 960 }, { 1152, 864 }, { 1600, 1200 }, { 1400, 1050 }, { 1176, 664 },
    { 1600, 1024 }, { 1920, 1440 }, { 2048, 1152 }, { 2048, 1536 }, { 2880, 1800 },
    { 5120, 1440 }, { 3840, 1600 }, { 3840, 2400 }, { 3840, 1080 }, { 5120, 2880 },
    { 5120, 2160 }, { 7680, 4320 }, { 1728, 1080 }
};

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
 *                 + its answers fit no size
 */
forward bool:GetPlayerScreenSize(playerid, &width = 0, &height = 0);

/**
 * @brief      Where the resolution of the game of a player came from.
 *
 * @param      playerid  The player.
 *
 * @return     - `SCREEN_SIZE_READ` from the answers of its client, within three
 *               pixels
 *             - `SCREEN_SIZE_GUESSED` the likeliest of several that fit its
 *               answers, so a script may ask the player
 *             - `SCREEN_SIZE_SET` with `SetPlayerScreenSize`
 *             - `SCREEN_SIZE_UNKNOWN` when it is not known
 */
forward SCREEN_SIZE:GetPlayerScreenSizeSource(playerid);

/**
 * @brief      The usual resolutions that fit the answers of the client of a
 *             player, the most common first, for a script to offer the player
 *             when the size is not known or guessed.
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
 *             them when `GetPlayerScreenSize` does not know it. It stays until
 *             the client answers something it does not fit.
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
 * @brief      `GetPlayerScreenAspect` may give another aspect while the size of
 *             the player is not known: their game reported another one, as when a
 *             window is resized and its size is read again, or their size was
 *             dropped.
 *
 * The return value is not used.
 *
 * @param      playerid  The player.
 * @param      aspect    The aspect, as `GetPlayerScreenAspect` gives it.
 */
event OnPlayerScreenAspectChange(playerid, Float:aspect);

/**
 * # Internal
 */

forward @SSI_ScreenWatch();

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

static stock bool:FitsAnswerInternal(playerid, SCREEN_READ:read, value) {
    return (value & gScreenReadBits[read]) == gScreen[playerid][E_SCREEN_ANSWER][read];
}

static stock bool:FitsAspectInternal(playerid, width, height) {
    return gScreen[playerid][E_SCREEN_FIX] != SCREEN_FIX_PRESENT || FitsAnswerInternal(playerid, SCREEN_READ_ASPECT, _:(float(width) / float(height)));
}

static stock bool:FitsSizeInternal(playerid, width, height) {
    if (!FitsAnswerInternal(playerid, SCREEN_READ_WIDTH, width)) {
        return false;
    }

    if (!FitsAnswerInternal(playerid, SCREEN_READ_HEIGHT, height)) {
        return false;
    }

    return FitsAspectInternal(playerid, width, height);
}

/**
 * What the client sent of its aspect, `(aspect - 1) * 255`, or `-1` before it did.
 */
static stock GetReportInternal(playerid) {
    new const
        Float:reported = GetPlayerCameraAspectRatio(playerid)
    ;

    return (reported < 1.0) ? -1 : floatround((reported - 1.0) * 255.0);
}

static stock bool:FitsReportInternal(width, height, report) {
    if (report == -1) {
        return true;
    }

    new const
        least = (width >= height) ? report : report - 1
    ;

    return (255 * width + (257 - least) * height) % (256 * height) <= height;
}

static stock bool:FitsRowInternal(playerid, height, Float:scale) {
    new const
        Float:row = float(height) * (scale * (1.0 / SCREEN_CANVAS_HEIGHT))
    ;

    if (!FitsAnswerInternal(playerid, SCREEN_READ_FONT_HEIGHT, _:row)) {
        return false;
    }

    return gScreen[playerid][E_SCREEN_FIT] != SCREEN_FIT_PRINT || FitsAnswerInternal(playerid, SCREEN_READ_PRINT_HEIGHT, _:(row * SCREEN_PRINT_HEIGHT));
}

static stock bool:FitsLensInternal(playerid, Float:tangent) {
    return FitsAnswerInternal(playerid, SCREEN_READ_LENS, _:(1.0 / tangent));
}

static stock bool:FitsRadarHeightInternal(playerid, height, bool:wide) {
    new const
        Float:row  = float(height) * (wide ? SCREEN_RADAR_WIDE_ROW : 1.0 / SCREEN_CANVAS_HEIGHT),
        Float:half = (wide ? SCREEN_RADAR_WIDE_HEIGHT : SCREEN_RADAR_HEIGHT) * row * 0.5
    ;

    return FitsAnswerInternal(playerid, SCREEN_READ_RADAR_Y, _:(float(height) - row * SCREEN_RADAR_BOTTOM + half + half));
}

static stock bool:FitsRadarInternal(playerid, width, height, bool:wide) {
    new const
        Float:aspect = float(width) / float(height)
    ;

    if (wide && aspect < SCREEN_RADAR_WIDE_ASPECT) {
        return false;
    }

    new const
        Float:column = float(width) * (wide ? SCREEN_RADAR_WIDE_COLUMN / aspect : 1.0 / SCREEN_CANVAS_WIDTH),
        Float:length = (wide ? SCREEN_RADAR_WIDE_WIDTH : SCREEN_RADAR_WIDTH) * column
    ;

    return FitsAnswerInternal(playerid, SCREEN_READ_RADAR_X, _:(length * 0.5 + column * SCREEN_RADAR_LEFT)) && FitsRadarHeightInternal(playerid, height, wide);
}

static stock bool:FitsHeightInternal(playerid, height) {
    switch (gScreen[playerid][E_SCREEN_FIT]) {
        case SCREEN_FIT_ANY: {
            return true;
        }

        case SCREEN_FIT_RADAR, SCREEN_FIT_LENS: {
            return FitsRadarHeightInternal(playerid, height, false) || FitsRadarHeightInternal(playerid, height, true);
        }

        default: {}
    }

    if (FitsRowInternal(playerid, height, 1.0)) {
        return true;
    }

    return gScreen[playerid][E_SCREEN_FIX] == SCREEN_FIX_PRESENT && FitsRowInternal(playerid, height, SCREEN_FIX_SCALE);
}

/**
 * The fix takes the scale of the width from the height.
 */
static stock bool:FitsWidthInternal(playerid, width, height) {
    new const
        SCREEN_FIT:fit = gScreen[playerid][E_SCREEN_FIT]
    ;

    if (fit == SCREEN_FIT_ANY || gScreen[playerid][E_SCREEN_FIX] == SCREEN_FIX_PRESENT) {
        return true;
    }

    if (fit == SCREEN_FIT_LENS && !FitsLensInternal(playerid, float(height) * SCREEN_LENS / float(width))) {
        return false;
    }

    if (fit == SCREEN_FIT_LENS || fit == SCREEN_FIT_RADAR) {
        return FitsRadarInternal(playerid, width, height, false) || FitsRadarInternal(playerid, width, height, true);
    }

    new const
        Float:column = float(width) * (1.0 / SCREEN_CANVAS_WIDTH)
    ;

    if (!FitsAnswerInternal(playerid, SCREEN_READ_FONT_WIDTH, _:(column * SCREEN_FONT_WIDTH))) {
        return false;
    }

    return fit != SCREEN_FIT_PRINT || FitsAnswerInternal(playerid, SCREEN_READ_PRINT_WIDTH, _:(column * SCREEN_PRINT_WIDTH));
}

static stock ListSizesInternal(playerid, SCREEN_READ:read, least, most, sizes[SCREEN_SIZE_RIVALS]) {
    new
        hidden,
        count
    ;

    do {
        new const
            size = gScreen[playerid][E_SCREEN_ANSWER][read] | hidden
        ;

        if (least <= size <= most) {
            sizes[count++] = size;
        }

        hidden = (hidden - SCREEN_SIZE_HIDDEN_BITS) & SCREEN_SIZE_HIDDEN_BITS;
    } while (hidden != 0);

    return count;
}

static stock FoundInternal(playerid, width, height, SCREEN_SIZE:source) {
    new const
        bool:same = gScreen[playerid][E_SCREEN_WIDTH] == width && gScreen[playerid][E_SCREEN_HEIGHT] == height
    ;

    if (same && gScreen[playerid][E_SCREEN_SOURCE] == source) {
        return;
    }

    gScreen[playerid][E_SCREEN_WIDTH]  = width;
    gScreen[playerid][E_SCREEN_HEIGHT] = height;
    gScreen[playerid][E_SCREEN_SOURCE] = source;

    call OnPlayerScreenSizeFound(playerid, width, height);
}

static stock ForgetInternal(playerid) {
    gScreen[playerid][E_SCREEN_WIDTH]  = 0;
    gScreen[playerid][E_SCREEN_HEIGHT] = 0;
    gScreen[playerid][E_SCREEN_SOURCE] = SCREEN_SIZE_UNKNOWN;

    call OnPlayerScreenAspectChange(playerid, GetPlayerScreenAspect(playerid));
}

/**
 * Finds the closest to 16:9 of all the sizes that fit.
 */
static stock bool:PickSizeInternal(playerid, report) {
    new
        widths[SCREEN_SIZE_RIVALS],
        heights[SCREEN_SIZE_RIVALS]
    ;

    new const
        widthCount  = ListSizesInternal(playerid, SCREEN_READ_WIDTH, SCREEN_WIDTH_MIN, SCREEN_WIDTH_MAX, widths),
        heightCount = ListSizesInternal(playerid, SCREEN_READ_HEIGHT, SCREEN_HEIGHT_MIN, SCREEN_HEIGHT_MAX, heights)
    ;

    new
        leastWidth = cellmax,
        mostWidth,
        leastHeight = cellmax,
        mostHeight
    ;

    new
        pickedWidth,
        pickedHeight,
        Float:pickedDistance
    ;

    for (new i; i != heightCount; ++i) {
        new const
            height = heights[i]
        ;

        if (!FitsHeightInternal(playerid, height)) {
            continue;
        }

        for (new j; j != widthCount; ++j) {
            new const
                width = widths[j]
            ;

            if (!FitsReportInternal(width, height, report)) {
                continue;
            }

            if (!FitsAspectInternal(playerid, width, height)) {
                continue;
            }

            if (!FitsWidthInternal(playerid, width, height)) {
                continue;
            }

            leastWidth  = min(leastWidth, width);
            mostWidth   = max(mostWidth, width);
            leastHeight = min(leastHeight, height);
            mostHeight  = height;

            new const
                Float:distance = floatabs(float(width) / float(height) - 16.0 / 9.0)
            ;

            if (pickedWidth != 0 && distance >= pickedDistance) {
                continue;
            }

            pickedDistance = distance;
            pickedWidth    = width;
            pickedHeight   = height;
        }
    }

    if (pickedWidth == 0) {
        return false;
    }

    new const
        spread = max(mostWidth - leastWidth, mostHeight - leastHeight)
    ;

    FoundInternal(playerid, pickedWidth, pickedHeight, (spread > SCREEN_SIZE_SPREAD) ? SCREEN_SIZE_GUESSED : SCREEN_SIZE_READ);

    return true;
}

/**
 * The client reports a new aspect up to a second late, so a usual size is not held
 * to it, and neither is any other when none fits it. Without the fix a size that
 * was read stays while it fits, and the integers alone replace none that fits them,
 * as the radar may be one of a mod.
 */
static stock FindSizeInternal(playerid) {
    new const
        width      = gScreen[playerid][E_SCREEN_WIDTH],
        height     = gScreen[playerid][E_SCREEN_HEIGHT],
        bool:kept  = width != 0 && FitsSizeInternal(playerid, width, height),
        bool:fixed = gScreen[playerid][E_SCREEN_FIX] == SCREEN_FIX_PRESENT,
        report     = fixed ? GetReportInternal(playerid) : -1
    ;

    if (kept && gScreen[playerid][E_SCREEN_SOURCE] == SCREEN_SIZE_SET) {
        gScreen[playerid][E_SCREEN_FIT] = SCREEN_FIT_ANY;

        return;
    }

    new
        widths[2],
        heights[2]
    ;

    for (new SCREEN_FIT:fit = gScreen[playerid][E_SCREEN_FIT]; fit != SCREEN_FIT_NONE; fit = (fit == SCREEN_FIT_RADAR) ? SCREEN_FIT_ANY : fit - SCREEN_FIT:1) {
        if (fit == SCREEN_FIT_LENS && (FitsLensInternal(playerid, SCREEN_LENS / SCREEN_LENS_NARROW) || FitsLensInternal(playerid, SCREEN_LENS / SCREEN_LENS_WIDE) || FitsLensInternal(playerid, SCREEN_LENS / SCREEN_LENS_BANDS))) {
            continue;
        }

        gScreen[playerid][E_SCREEN_FIT] = fit;

        if (kept && !fixed && (fit == SCREEN_FIT_ANY || gScreen[playerid][E_SCREEN_SOURCE] == SCREEN_SIZE_READ && FitsHeightInternal(playerid, height) && FitsWidthInternal(playerid, width, height))) {
            return;
        }

        new const
            bool:told = fixed || fit != SCREEN_FIT_ANY,
            usual     = GetPlayerUsualScreenSizes(playerid, widths, heights)
        ;

        if (usual != 0) {
            FoundInternal(playerid, widths[0], heights[0], (told && usual == 1) ? SCREEN_SIZE_READ : SCREEN_SIZE_GUESSED);

            return;
        }

        if (told && PickSizeInternal(playerid, report)) {
            return;
        }
    }

    if (fixed && PickSizeInternal(playerid, -1)) {
        return;
    }

    if (width != 0) {
        ForgetInternal(playerid);
    }
}

static stock AskInternal(playerid, SCREEN_READ:from, SCREEN_READ:to) {
    new const
        offset = gScreen[playerid][E_SCREEN_OFFSET] % SCREEN_CHECK_OFFSET_MAX + SCREEN_CHECK_OFFSET_STEP
    ;

    gScreen[playerid][E_SCREEN_OFFSET] = offset;

    for (new SCREEN_READ:read = from; read != to; ++read) {
        gScreen[playerid][E_SCREEN_MISSING][read] = gScreenReadBits[read];

        for (new byte; byte != SCREEN_READ_BYTES; ++byte) {
            if (!(gScreenReadBits[read] & (0xFF << (byte * charbits)))) {
                continue;
            }

            SendClientCheck(playerid, SCREEN_CHECK, gScreenReadAddress[read] + byte - offset, offset, 1);

            gScreen[playerid][E_SCREEN_PENDING] += 1;
        }
    }
}

static stock AskAgainInternal(playerid) {
    if (gScreen[playerid][E_SCREEN_FIX] == SCREEN_FIX_PRESENT) {
        AskInternal(playerid, SCREEN_READ_ASPECT, SCREEN_READ_RADAR_X);
    } else {
        AskInternal(playerid, SCREEN_READ_WIDTH, SCREEN_READ);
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

    if (gScreen[playerid][E_SCREEN_WIDTH] == 0) {
        return false;
    }

    width  = gScreen[playerid][E_SCREEN_WIDTH];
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

    if (!gScreen[playerid][E_SCREEN_ANSWERED]) {
        return 0;
    }

    new
        count
    ;

    for (new i; i != sizeof (gScreenUsual) && count != size; ++i) {
        new const
            width  = gScreenUsual[i][0],
            height = gScreenUsual[i][1]
        ;

        if (!FitsSizeInternal(playerid, width, height)) {
            continue;
        }

        if (!FitsHeightInternal(playerid, height)) {
            continue;
        }

        if (!FitsWidthInternal(playerid, width, height)) {
            continue;
        }

        widths[count]    = width;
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

    if (gScreen[playerid][E_SCREEN_ANSWERED] && !FitsSizeInternal(playerid, width, height)) {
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

    if (Collection_Add(ScreenWatched, playerid) && Collection_Count(ScreenWatched) == 1) {
        gScreenTimer = SetTimer("@SSI_ScreenWatch", SCREEN_WATCH_INTERVAL, true);
    }

    if (!IsPlayerUsingOfficialClient(playerid)) {
        return 1;
    }

    gScreen[playerid][E_SCREEN_FIT] = SCREEN_FIT_PRINT;

    AskInternal(playerid, SCREEN_READ_FIX, SCREEN_READ_RADAR_X);

    return 1;
}

hook OnPlayerDisconnect(playerid, reason) {
    if (Collection_Remove(ScreenWatched, playerid) && Collection_Count(ScreenWatched) == 0) {
        KillTimer(gScreenTimer);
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
        round            = gScreen[playerid][E_SCREEN_ROUND],
        first            = gScreenWatch[round][E_SCREEN_WATCH_FIRST],
        SCREEN_READ:from = gScreenWatch[round][E_SCREEN_WATCH_READ]
    ;

    if (memaddr == gScreenReadAddress[from] + first) {
        gScreen[playerid][E_SCREEN_WAITED] = 0;

        if (gScreen[playerid][E_SCREEN_PENDING] != 0) {
            return 1;
        }

        new
            same
        ;

        for (new i = first; i != first + gScreenWatch[round][E_SCREEN_WATCH_BYTES]; ++i) {
            same ^= gScreen[playerid][E_SCREEN_ANSWER][from + SCREEN_READ:(i / SCREEN_READ_BYTES)] >>> (i % SCREEN_READ_BYTES * charbits);
        }

        if ((same ^ retndata) & SCREEN_CHECK_BITS) {
            AskAgainInternal(playerid);
        }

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
            shift = byte * charbits,
            bits  = gScreenReadBits[read] & (0xFF << shift),
            value = (retndata << shift) & bits
        ;

        if (!(gScreen[playerid][E_SCREEN_MISSING][read] & bits)) {
            return 1;
        }

        gScreen[playerid][E_SCREEN_MISSING][read] &= ~bits;
        gScreen[playerid][E_SCREEN_PENDING]       -= 1;

        if ((gScreen[playerid][E_SCREEN_ANSWER][read] & bits) != value) {
            if (gScreen[playerid][E_SCREEN_ANSWERED]) {
                gScreen[playerid][E_SCREEN_ANSWERED] = false;
                gScreen[playerid][E_SCREEN_FIT]      = (gScreen[playerid][E_SCREEN_FIX] == SCREEN_FIX_PRESENT) ? SCREEN_FIT_ANY : SCREEN_FIT_LENS;
            }

            gScreen[playerid][E_SCREEN_ANSWER][read] = gScreen[playerid][E_SCREEN_ANSWER][read] & ~bits | value;
        }

        if (read == SCREEN_READ_FIX && gScreen[playerid][E_SCREEN_MISSING][read] == 0) {
            new const
                SCREEN_FIX:fix = FitsAnswerInternal(playerid, read, SCREEN_FIX_ORIGINAL) ? SCREEN_FIX_ABSENT : SCREEN_FIX_PRESENT
            ;

            gScreen[playerid][E_SCREEN_FIX] = fix;

            call OnPlayerWidescreenFixChecked(playerid, fix);
        }

        if (gScreen[playerid][E_SCREEN_PENDING] == 0 && !gScreen[playerid][E_SCREEN_ANSWERED]) {
            gScreen[playerid][E_SCREEN_ANSWERED] = true;
            gScreen[playerid][E_SCREEN_ROUND]    = sizeof (gScreenWatch) - 1;

            FindSizeInternal(playerid);
        }

        return 1;
    }

    return 1;
}

public @SSI_ScreenWatch() {
    foreach (new playerid : ScreenWatched) {
        new const
            Float:reported = GetPlayerCameraAspectRatio(playerid)
        ;

        if (reported != gScreen[playerid][E_SCREEN_REPORTED]) {
            gScreen[playerid][E_SCREEN_REPORTED] = reported;

            if (gScreen[playerid][E_SCREEN_ANSWERED]) {
                FindSizeInternal(playerid);
            }

            if (gScreen[playerid][E_SCREEN_WIDTH] == 0) {
                call OnPlayerScreenAspectChange(playerid, GetPlayerScreenAspect(playerid));
            } else if (!gScreen[playerid][E_SCREEN_ANSWERED] && IsReportedAspectRealInternal(playerid, reported) && !FitsReportInternal(gScreen[playerid][E_SCREEN_WIDTH], gScreen[playerid][E_SCREEN_HEIGHT], GetReportInternal(playerid))) {
                ForgetInternal(playerid);
            }
        }

        if (!gScreen[playerid][E_SCREEN_ANSWERED] || gScreen[playerid][E_SCREEN_PENDING] != 0) {
            continue;
        }

        if (gScreen[playerid][E_SCREEN_WAITED] != 0) {
            if (++gScreen[playerid][E_SCREEN_WAITED] > SCREEN_STOPPED_ROUNDS) {
                AskAgainInternal(playerid);
            }

            continue;
        }

        new
            round = gScreen[playerid][E_SCREEN_ROUND]
        ;

        do {
            round = (round + 1) % sizeof (gScreenWatch);
        } while (gScreenWatch[round][E_SCREEN_WATCH_FIX] != SCREEN_FIX_UNKNOWN && gScreenWatch[round][E_SCREEN_WATCH_FIX] != gScreen[playerid][E_SCREEN_FIX]);

        new const
            SCREEN_READ:from = gScreenWatch[round][E_SCREEN_WATCH_READ]
        ;

        gScreen[playerid][E_SCREEN_ROUND]  = round;
        gScreen[playerid][E_SCREEN_WAITED] = 1;

        SendClientCheck(playerid, SCREEN_CHECK, gScreenReadAddress[from] + gScreenWatch[round][E_SCREEN_WATCH_FIRST], 0, gScreenWatch[round][E_SCREEN_WATCH_BYTES]);
    }

    return 1;
}
