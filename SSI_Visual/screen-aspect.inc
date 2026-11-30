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
 *   height are read as integers, its width as a float and its height over 448,
 *   and the sizes those bits allow are narrowed by the aspect with the
 *   Widescreen Fix, or else by the usual resolutions. A size found that way, or
 *   given with `SetPlayerScreenSize`, makes the aspect exact and lets a script
 *   lay textdraws out in whole pixels.
 * - Without a size, the aspect comes from `GetPlayerCameraAspectRatio`, which is
 *   the real screen only with the Widescreen Fix. Without it the game reports
 *   1.3333 or 1.7764, its own widescreen option, whatever the screen is. The
 *   client is asked whether it runs the fix. Until it answers, and for other
 *   clients, those two values are taken as the option. A screen that is not
 *   known gives `SCREEN_ASPECT_DEFAULT`.
 * - The client sends `(aspect - 1) * 255` in one byte, so a screen wider than
 *   2:1 comes back less 256/255. A value between 1.30 and 1.40 other than 4:3
 *   is taken as such a screen.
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
 * Client check 5 keeps these bits of each byte it reads.
 */
#define SCREEN_CHECK (0x5)
#define SCREEN_CHECK_BITS (0xCC)
#define SCREEN_CHECK_OFFSETS (64)

/**
 * The fix rewrites the code that draws the HUD. A read of 4 bytes there gives
 * 4 on the code of the game.
 */
#define SCREEN_FIX_ADDRESS (0x589348)
#define SCREEN_FIX_ORIGINAL (4)
#define SCREEN_FIX_BYTES (4)

#define SCREEN_FIX_HUD_SCALE (0.8)

#define SCREEN_SIZE_READS (10)
#define SCREEN_WIDTH_MIN (320)
#define SCREEN_WIDTH_MAX (7680)
#define SCREEN_HEIGHT_MIN (200)
#define SCREEN_HEIGHT_MAX (4320)
#define SCREEN_SIZE_CANDIDATES (128)

/**
 * The bytes read for the size: RsGlobal.maximumWidth, the bytes of a float copy
 * of the width that are not always zero, RsGlobal.maximumHeight, and the upper
 * bytes of the height of one canvas row in pixels, which the Widescreen Fix
 * multiplies by its HudHeightScale.
 */
static stock const gScreenReads[SCREEN_SIZE_READS] = {
    0xC17044, 0xC17045,
    0xC71A71, 0xC71A72, 0xC71A73,
    0xC17048, 0xC17049,
    0xC71A69, 0xC71A6A, 0xC71A6B
};

/**
 * The resolutions that settle a size the bits leave open when the client does
 * not report its aspect.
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

enum SCREEN_FIX {
    SCREEN_FIX_UNKNOWN,
    SCREEN_FIX_ABSENT,
    SCREEN_FIX_PRESENT
};

static enum _:E_SCREEN_PLAYER {
    SCREEN_FIX:E_SCREEN_FIX,
    E_SCREEN_OFFSET,
    E_SCREEN_ANSWER[SCREEN_SIZE_READS],
    E_SCREEN_ANSWERS,
    E_SCREEN_WIDTH,
    E_SCREEN_HEIGHT,
    Float:E_SCREEN_TRIED
};

static
    gScreen[MAX_PLAYERS][E_SCREEN_PLAYER]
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
 * @return     - `true` it is known
 *             - `false` when:
 *                 + the player is not connected
 *                 + the client did not answer, or is not the official one
 *                 + more than one size fits its answers
 */
forward bool:GetPlayerScreenSize(playerid, &width = 0, &height = 0);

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
 * @brief      The resolution of the game of a player became known, found from
 *             its answers or set.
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

/**
 * A player who reported an aspect of 1.0 or more is connected, so their row of
 * the array is read without asking.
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

static stock bool:FitsWidthInternal(playerid, width) {
    new const
        bits = _:float(width)
    ;

    return (width & SCREEN_CHECK_BITS) == gScreen[playerid][E_SCREEN_ANSWER][0]
        && ((width >>> 8) & SCREEN_CHECK_BITS) == gScreen[playerid][E_SCREEN_ANSWER][1]
        && ((bits >>> 8) & SCREEN_CHECK_BITS) == gScreen[playerid][E_SCREEN_ANSWER][2]
        && ((bits >>> 16) & SCREEN_CHECK_BITS) == gScreen[playerid][E_SCREEN_ANSWER][3]
        && ((bits >>> 24) & SCREEN_CHECK_BITS) == gScreen[playerid][E_SCREEN_ANSWER][4];
}

static stock bool:FitsHeightScaleInternal(playerid, height, Float:factor) {
    new const
        bits = _:(float(height) / SCREEN_CANVAS_HEIGHT * factor)
    ;

    return ((bits >>> 8) & SCREEN_CHECK_BITS) == gScreen[playerid][E_SCREEN_ANSWER][7]
        && ((bits >>> 16) & SCREEN_CHECK_BITS) == gScreen[playerid][E_SCREEN_ANSWER][8]
        && ((bits >>> 24) & SCREEN_CHECK_BITS) == gScreen[playerid][E_SCREEN_ANSWER][9];
}

/**
 * The game multiplies the height by 1/448, so the lowest byte of the float may
 * differ in its last bit and is not read. The Widescreen Fix multiplies it by
 * its HudHeightScale too, `SCREEN_FIX_HUD_SCALE` unless the player changed it,
 * so `scaled` false leaves that float out for such a player.
 */
static stock bool:FitsHeightInternal(playerid, height, bool:scaled) {
    if ((height & SCREEN_CHECK_BITS) != gScreen[playerid][E_SCREEN_ANSWER][5]) {
        return false;
    }

    if (((height >>> 8) & SCREEN_CHECK_BITS) != gScreen[playerid][E_SCREEN_ANSWER][6]) {
        return false;
    }

    return !scaled || FitsHeightScaleInternal(playerid, height, 1.0) || FitsHeightScaleInternal(playerid, height, SCREEN_FIX_HUD_SCALE);
}

/**
 * Whether a size gives the aspect the client reported, which it sends in steps
 * of 1/255 that wrap above 2:1.
 */
static stock bool:FitsAspectInternal(width, height, Float:reported) {
    new const
        Float:steps = (float(width) / float(height) - reported) * 255.0
    ;

    return floatabs(steps - 256.0 * float(floatround(steps / 256.0))) < 1.0;
}

static stock FoundInternal(playerid, width, height) {
    gScreen[playerid][E_SCREEN_WIDTH] = width;
    gScreen[playerid][E_SCREEN_HEIGHT] = height;

    call OnPlayerScreenSizeFound(playerid, width, height);
}

/**
 * Lists every width and height the answers allow and keeps the one pair that
 * the reported aspect, with the fix, or the usual resolutions leave. No read
 * shows the lowest bit of the width, so the aspect alone may leave a width and
 * the next one, and the even one is taken.
 */
static stock FindSizeInternal(playerid) {
    new
        widths[SCREEN_SIZE_CANDIDATES],
        heights[SCREEN_SIZE_CANDIDATES],
        widthCount,
        heightCount
    ;

    for (new width = SCREEN_WIDTH_MIN; width <= SCREEN_WIDTH_MAX && widthCount != SCREEN_SIZE_CANDIDATES; ++width) {
        if (FitsWidthInternal(playerid, width)) {
            widths[widthCount++] = width;
        }
    }

    new
        bool:scaled = true
    ;

    for (new height = SCREEN_HEIGHT_MIN; height <= SCREEN_HEIGHT_MAX && heightCount != SCREEN_SIZE_CANDIDATES; ++height) {
        if (FitsHeightInternal(playerid, height, true)) {
            heights[heightCount++] = height;
        }
    }

    if (heightCount == 0) {
        scaled = false;

        for (new height = SCREEN_HEIGHT_MIN; height <= SCREEN_HEIGHT_MAX && heightCount != SCREEN_SIZE_CANDIDATES; ++height) {
            if (FitsHeightInternal(playerid, height, false)) {
                heights[heightCount++] = height;
            }
        }
    }

    if (widthCount == 1 && heightCount == 1) {
        FoundInternal(playerid, widths[0], heights[0]);

        return;
    }

    new const
        Float:reported = GetPlayerCameraAspectRatio(playerid)
    ;

    new const
        bool:reports = gScreen[playerid][E_SCREEN_FIX] == SCREEN_FIX_PRESENT && reported >= 1.0
    ;

    new
        width,
        height,
        matches,
        evenWidth,
        evenHeight,
        evenMatches
    ;

    if (reports) {
        gScreen[playerid][E_SCREEN_TRIED] = reported;

        for (new i; i != widthCount; ++i) {
            for (new j; j != heightCount; ++j) {
                if (!FitsAspectInternal(widths[i], heights[j], reported)) {
                    continue;
                }

                width = widths[i];
                height = heights[j];
                matches += 1;

                if (widths[i] % 2 == 0) {
                    evenWidth = widths[i];
                    evenHeight = heights[j];
                    evenMatches += 1;
                }
            }
        }

        if (matches == 1) {
            FoundInternal(playerid, width, height);

            return;
        }

        if (evenMatches == 1) {
            FoundInternal(playerid, evenWidth, evenHeight);

            return;
        }
    }

    matches = 0;

    for (new i; i != sizeof (gScreenUsual); ++i) {
        if (!FitsWidthInternal(playerid, gScreenUsual[i][0])) {
            continue;
        }

        if (!FitsHeightInternal(playerid, gScreenUsual[i][1], scaled)) {
            continue;
        }

        if (reports && !FitsAspectInternal(gScreenUsual[i][0], gScreenUsual[i][1], reported)) {
            continue;
        }

        width = gScreenUsual[i][0];
        height = gScreenUsual[i][1];
        matches += 1;
    }

    if (matches == 1) {
        FoundInternal(playerid, width, height);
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

/**
 * A size left open while the aspect was not reported yet is looked for again
 * once the fix reports one.
 */
stock bool:GetPlayerScreenSize(playerid, &width = 0, &height = 0) {
    if (!IsPlayerConnected(playerid)) {
        return false;
    }

    if (gScreen[playerid][E_SCREEN_WIDTH] == 0 && gScreen[playerid][E_SCREEN_ANSWERS] == SCREEN_SIZE_READS && gScreen[playerid][E_SCREEN_FIX] == SCREEN_FIX_PRESENT) {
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

    if (gScreen[playerid][E_SCREEN_ANSWERS] == SCREEN_SIZE_READS && !FitsWidthInternal(playerid, width)) {
        return false;
    }

    if (gScreen[playerid][E_SCREEN_ANSWERS] == SCREEN_SIZE_READS && !FitsHeightInternal(playerid, height, false)) {
        return false;
    }

    FoundInternal(playerid, width, height);

    return true;
}

/**
 * # Calls
 */

/**
 * Each address is asked as a base and a random offset of the player, as
 * anticheats do. An answer brings the base back, and the offset added to it
 * gives the address it belongs to.
 */
hook OnPlayerConnect(playerid) {
    gScreen[playerid][E_SCREEN_FIX] = SCREEN_FIX_UNKNOWN;
    gScreen[playerid][E_SCREEN_OFFSET] = 0;
    gScreen[playerid][E_SCREEN_ANSWERS] = 0;
    gScreen[playerid][E_SCREEN_WIDTH] = 0;
    gScreen[playerid][E_SCREEN_HEIGHT] = 0;
    gScreen[playerid][E_SCREEN_TRIED] = 0.0;

    for (new i; i != SCREEN_SIZE_READS; ++i) {
        gScreen[playerid][E_SCREEN_ANSWER][i] = -1;
    }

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
    SendClientCheck(playerid, SCREEN_CHECK, SCREEN_FIX_ADDRESS - offset, offset, SCREEN_FIX_BYTES);

    for (new i; i != SCREEN_SIZE_READS; ++i) {
        SendClientCheck(playerid, SCREEN_CHECK, gScreenReads[i] - offset, offset, 1);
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

    if (address == SCREEN_FIX_ADDRESS && gScreen[playerid][E_SCREEN_FIX] == SCREEN_FIX_UNKNOWN) {
        new const
            SCREEN_FIX:fix = (retndata == SCREEN_FIX_ORIGINAL) ? SCREEN_FIX_ABSENT : SCREEN_FIX_PRESENT
        ;

        gScreen[playerid][E_SCREEN_FIX] = fix;

        call OnPlayerWidescreenFixChecked(playerid, fix);

        return 1;
    }

    for (new i; i != SCREEN_SIZE_READS; ++i) {
        if (gScreenReads[i] == address && gScreen[playerid][E_SCREEN_ANSWER][i] == -1) {
            gScreen[playerid][E_SCREEN_ANSWER][i] = retndata;

            if (++gScreen[playerid][E_SCREEN_ANSWERS] == SCREEN_SIZE_READS) {
                FindSizeInternal(playerid);
            }

            break;
        }
    }

    return 1;
}
