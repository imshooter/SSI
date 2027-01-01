#if defined _INC_SSI_RESET
    #endinput
#endif
#define _INC_SSI_RESET

#include <SSI\server>
#include <SSI\version>
#include <SSI\hooks>

/**
 * One place to put the data of a player back to its start:
 *
 *     #include <SSI\reset>
 *     #include <SSI\hooks>
 *
 *     static
 *         House:gPlayerHouse[MAX_PLAYERS]
 *     ;
 *
 *     hook OnPlayerReset(playerid) {
 *         gPlayerHouse[playerid] = INVALID_HOUSE_ID;
 *
 *         return 0;
 *     }
 *
 * It runs for a player who connects, before the other hooks of
 * `OnPlayerConnect`, and for one who leaves, after the hooks and the public of
 * `OnPlayerDisconnect`, so those still read the data. It also runs for every id
 * when the script starts. After a `gmx` the players are in the server before
 * they connect to the new game mode, and a record whose empty value is not `0`
 * would name something that exists until then.
 *
 * - A hook only writes the start values. It may run twice in a row for the same
 *   id, and for ids with nobody there.
 * - Include it before the files whose early hooks read the data of a player,
 *   as early hooks run in the order of the includes.
 * - A hook that ends the chain of `OnPlayerDisconnect` keeps it from running
 *   there, and the next player with the id is reset when they connect.
 */

/**
 * # Events
 */

/**
 * @brief      The data of a player goes back to its start.
 *
 * @param      playerid  The player, or an id with nobody there.
 *
 * @return     - `0` later hooks still run
 *             - `~1` the chain ends here
 */
event OnPlayerReset(playerid);

/**
 * # Internal
 */

static stock SSI_ResetEveryIdInternal() {
    for (new playerid; playerid != MAX_PLAYERS; ++playerid) {
        call OnPlayerReset(playerid);
    }
}

/**
 * # Calls
 */

#if defined FILTERSCRIPT
    hook early OnFilterScriptInit() {
        SSI_ResetEveryIdInternal();

        return 1;
    }
#else
    hook early OnGameModeInit() {
        SSI_ResetEveryIdInternal();

        return 1;
    }
#endif

hook early OnPlayerConnect(playerid) {
    call OnPlayerReset(playerid);

    return 1;
}

hook late OnPlayerDisconnect(playerid, reason) {
    call OnPlayerReset(playerid);

    return 1;
}
