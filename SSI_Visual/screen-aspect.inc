#if defined _INC_SSI_VISUAL_SCREEN_ASPECT
    #endinput
#endif
#define _INC_SSI_VISUAL_SCREEN_ASPECT

#include <open.mp>
#include <SSI\hooks>

/**
 * The shape of the screen of a player, for textdraws that keep their own shape
 * on any screen.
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
 * The resolution changes nothing: the canvas grows with the screen, so every
 * shape keeps its proportions in pixels at any size.
 *
 * - The aspect comes from `GetPlayerCameraAspectRatio`, which is the real
 *   screen only with the Widescreen Fix. Without it the game reports 1.3333 or
 *   1.7764, its own widescreen option, whatever the screen is. The official
 *   client is asked whether it runs the fix when it connects. Until it answers,
 *   and for other clients, those two values are taken as the option. A screen
 *   that is not known gives `SCREEN_ASPECT_DEFAULT`.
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
 * The fix rewrites the code that draws the HUD. A read of 4 bytes there gives
 * 4 on the code of the game.
 */
#define SCREEN_FIX_CHECK (0x5)
#define SCREEN_FIX_CHECK_ADDRESS (0x589348)
#define SCREEN_FIX_CHECK_ORIGINAL (4)
#define SCREEN_FIX_CHECK_OFFSETS (64)
#define SCREEN_FIX_CHECK_BYTES (4)

enum SCREEN_FIX {
    SCREEN_FIX_UNKNOWN,
    SCREEN_FIX_ABSENT,
    SCREEN_FIX_PRESENT
};

static enum _:E_SCREEN_PLAYER {
    SCREEN_FIX:E_SCREEN_FIX,
    E_SCREEN_FIX_ASKED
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
 * @return     - the aspect
 *             - `SCREEN_ASPECT_DEFAULT` when it is not known
 */
forward Float:GetPlayerScreenAspect(playerid);

/**
 * @brief      Whether the game of a player reports the real shape of its
 *             screen, which it does with the Widescreen Fix.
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

/**
 * # External
 */

stock Float:GetPlayerScreenAspect(playerid) {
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
    return IsReportedAspectRealInternal(playerid, GetPlayerCameraAspectRatio(playerid));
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
 * # Calls
 */

/**
 * The address is split into a base and a random offset, as anticheats ask, so
 * the answer is matched by the base sent.
 */
hook OnPlayerConnect(playerid) {
    gScreen[playerid][E_SCREEN_FIX] = SCREEN_FIX_UNKNOWN;
    gScreen[playerid][E_SCREEN_FIX_ASKED] = 0;

    if (IsPlayerNPC(playerid)) {
        return 1;
    }

    if (!IsPlayerUsingOfficialClient(playerid)) {
        return 1;
    }

    new const
        offset = random(SCREEN_FIX_CHECK_OFFSETS) * SCREEN_FIX_CHECK_BYTES
    ;

    gScreen[playerid][E_SCREEN_FIX_ASKED] = SCREEN_FIX_CHECK_ADDRESS - offset;
    SendClientCheck(playerid, SCREEN_FIX_CHECK, SCREEN_FIX_CHECK_ADDRESS - offset, offset, SCREEN_FIX_CHECK_BYTES);

    return 1;
}

hook OnClientCheckResponse(playerid, actionid, memaddr, retndata) {
    if (actionid != SCREEN_FIX_CHECK) {
        return 1;
    }

    if (memaddr != gScreen[playerid][E_SCREEN_FIX_ASKED]) {
        return 1;
    }

    new const
        SCREEN_FIX:fix = (retndata == SCREEN_FIX_CHECK_ORIGINAL) ? SCREEN_FIX_ABSENT : SCREEN_FIX_PRESENT
    ;

    gScreen[playerid][E_SCREEN_FIX] = fix;
    gScreen[playerid][E_SCREEN_FIX_ASKED] = 0;

    call OnPlayerWidescreenFixChecked(playerid, fix);

    return 1;
}
