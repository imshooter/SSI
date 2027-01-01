#if defined _INC_SSI_COOLDOWN
    #endinput
#endif
#define _INC_SSI_COOLDOWN

#include <SSI\server>
#include <SSI\version>

/**
 * Cooldowns keep, for each id, how long it waits before it may do something
 * again:
 *
 *     #include <SSI\cooldown>
 *
 *     static
 *         Cooldown:Heal<MAX_PLAYERS>
 *     ;
 *
 *     if (!Cooldown_Start(Heal, playerid, 5000)) {
 *         SendClientMessage(playerid, -1, "Wait %i ms.", Cooldown_Left(Heal, playerid));
 *
 *         return 1;
 *     }
 *
 * - `Cooldown_Start` asks and starts in one call, so the second of two calls
 *   made at once is the one refused.
 * - Times are in milliseconds and read from `GetTickCount`, compared by their
 *   difference, so the count wraps around with no id left waiting.
 * - No timer runs. An id that is never asked about again costs nothing.
 * - The cooldowns of a player stay with the id when they leave. A script that
 *   does not want them on the next player calls `Cooldown_Reset` when one
 *   connects, as from `OnPlayerReset` of `SSI\reset`.
 * - Ids take any tag.
 */

/**
 * # Header
 */

#define Cooldown:%0<%1> %0

/**
 * # Functions
 */

/**
 * @brief      Start the cooldown of an id, unless it is running.
 *
 * @param      cooldown  The cooldown.
 * @param      id        The id.
 * @param      time      How long it waits, in milliseconds.
 *
 * @return     - `true` it started, the id may go on
 *             - `false` it was running, or the id is out of range
 */
forward bool:Cooldown_Start(Cooldown:cooldown<>, id, time);
#define Cooldown_Start(%0,%1,%2) SSI@Cooldown_Start(%0@SSI_until, %0@SSI_time, sizeof %0@SSI_time, _:(%1), (%2))

/**
 * @brief      How long an id still waits.
 *
 * @param      cooldown  The cooldown.
 * @param      id        The id.
 *
 * @return     - the time left, in milliseconds
 *             - `0` it is not running, or the id is out of range
 */
forward Cooldown_Left(Cooldown:cooldown<>, id);
#define Cooldown_Left(%0,%1) SSI@Cooldown_Left(%0@SSI_until, %0@SSI_time, sizeof %0@SSI_time, _:(%1))

/**
 * @brief      End the cooldown of an id, as if it never started.
 *
 * @param      cooldown  The cooldown.
 * @param      id        The id.
 */
forward Cooldown_Reset(Cooldown:cooldown<>, id);
#define Cooldown_Reset(%0,%1) SSI@Cooldown_Reset(%0@SSI_time, sizeof %0@SSI_time, _:(%1))

/**
 * # Internal
 */

stock SSI@Cooldown_Left(const until[], const time[], size, id) {
    if (id < 0) {
        return 0;
    }

    if (id >= size) {
        return 0;
    }

    new const
        left = until[id] - GetTickCount()
    ;

    return (0 < left <= time[id]) ? left : 0;
}

stock bool:SSI@Cooldown_Start(until[], time[], size, id, wait) {
    if (id < 0) {
        return false;
    }

    if (id >= size) {
        return false;
    }

    new const
        now = GetTickCount()
    ;

    if (0 < until[id] - now <= time[id]) {
        return false;
    }

    until[id] = now + wait;
    time[id] = wait;

    return true;
}

stock SSI@Cooldown_Reset(time[], size, id) {
    if (id < 0) {
        return;
    }

    if (id >= size) {
        return;
    }

    time[id] = 0;
}

/**
 * # External
 */

#undef Cooldown

#define Cooldown:%0<%1> %0@SSI_until[_:(%1)], %0@SSI_time[_:(%1)]
