#if defined _INC_SSI_PLAYER_ANIMATION_PRELOAD
    #endinput
#endif
#define _INC_SSI_PLAYER_ANIMATION_PRELOAD

#include <open.mp>

#include <SSI\hooks>

/**
 * Animation libraries loaded ahead. The game loads an animation library the
 * first time one of its animations is played, and that first animation does
 * not play. The libraries given to `PreloadAnimationLibrary` are loaded as each
 * player connects, so the first animation a script plays shows like the
 * others. Bots of the server are left out.
 *
 * Give only the libraries the scripts play: every library is read from disk
 * by the game, and all of them at once stall it for seconds. PED is always
 * loaded.
 *
 * They are not asked in `OnPlayerSpawn`: an animation that does not exist takes
 * the falling one from a character still in the air, and the game closes when it
 * lands without any.
 */

/**
 * # Header
 */

#if !defined MAX_PRELOADED_ANIMATION_LIBRARIES
    #define MAX_PRELOADED_ANIMATION_LIBRARIES (32)
#endif

#define MAX_ANIMATION_LIBRARY_NAME (16)

static
    gPreloadedLibrary[MAX_PRELOADED_ANIMATION_LIBRARIES][MAX_ANIMATION_LIBRARY_NAME],
    gPreloadedLibraries
;

/**
 * # Functions
 */

/**
 * @brief      Load an animation library for every player as they connect.
 *
 * @param      library  The library, such as `"GYMNASIUM"`.
 *
 * @return     - `true` it is loaded from now on, or was already
 *             - `false` there are `MAX_PRELOADED_ANIMATION_LIBRARIES` already
 */
forward bool:PreloadAnimationLibrary(const library[]);

/**
 * # External
 */

stock bool:PreloadAnimationLibrary(const library[]) {
    for (new i; i != gPreloadedLibraries; ++i) {
        if (strequal(gPreloadedLibrary[i], library, true)) {
            return true;
        }
    }

    if (gPreloadedLibraries == MAX_PRELOADED_ANIMATION_LIBRARIES) {
        return false;
    }

    strcopy(gPreloadedLibrary[gPreloadedLibraries++], library);

    return true;
}

/**
 * # Calls
 */

hook OnPlayerConnect(playerid) {
    if (IsPlayerNPC(playerid)) {
        return 1;
    }

    for (new i; i != gPreloadedLibraries; ++i) {
        ApplyAnimation(playerid, gPreloadedLibrary[i], "null", 4.1, false, false, false, false, 0, SYNC_NONE);
    }

    return 1;
}
