#if defined _INC_SSI_EXTRA_ASYNC_BCRYPT
    #endinput
#endif
#define _INC_SSI_EXTRA_ASYNC_BCRYPT

#include <SSI\server>
#include <bcrypt>
#include <SSI\async>

/**
 * Passwords hashed and checked with bcrypt, waited for with `await`:
 *
 *     #include <SSI_Extra\async-bcrypt>
 *
 *     Register(playerid, const password[]) {
 *         new
 *             hash[BCRYPT_HASH_LENGTH]
 *         ;
 *
 *         new const
 *             hashed = await_str(hash)<playerid> BCrypt_HashAsync(password)
 *         ;
 *
 *         if (!hashed) {
 *             return;
 *         }
 *
 *         SavePassword(playerid, hash);
 *     }
 *
 *     Login(playerid, const password[], const hash[]) {
 *         new const
 *             match = await<playerid> BCrypt_CheckAsync(password, hash)
 *         ;
 *
 *         if (match) {
 *             SpawnPlayer(playerid);
 *         }
 *     }
 *
 * - The work runs on another thread, and the function goes on in the main one.
 * - A hash is the string of its async task, read by `await_str`, and the
 *   `await` gives its first character. `0` is a hash that could not be made.
 * - A check gives `1` when the text matches and `0` when it does not or could
 *   not be checked, so a failure never lets a password in.
 * - The plugin never answers a hash or a cost it cannot read. Both are looked
 *   at here first and get `0` at once, so the function always goes on.
 */

/**
 * # Header
 */

#if SSI_ASYNC_ARRAY_CELLS < BCRYPT_HASH_LENGTH
    #error SSI_ASYNC_ARRAY_CELLS is below BCRYPT_HASH_LENGTH, so a hash does not fit an async task.
#endif

static stock const SSI@bcryptDigit[] = "./ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";

/**
 * # Functions
 */

/**
 * @brief      Hash a text, and give the async task of the hash.
 *
 * @param      input  The text.
 * @param      cost   The work factor, from `4` to `31`.
 *
 * @return     - the async task, made once, that gets the hash as its string,
 *               `0` without, as with a cost out of range
 *             - `INVALID_ASYNC_TASK` when `MAX_ASYNC_TASKS` exist
 */
forward AsyncTask:BCrypt_HashAsync(const input[], cost = BCRYPT_COST);

/**
 * @brief      Check a text against a hash, and give the async task of the
 *             answer.
 *
 * @param      input  The text.
 * @param      hash   The hash.
 *
 * @return     - the async task, made once, that gets `1` when they match and
 *               `0` when they do not or `hash` is not a hash of bcrypt
 *             - `INVALID_ASYNC_TASK` when `MAX_ASYNC_TASKS` exist
 */
forward AsyncTask:BCrypt_CheckAsync(const input[], const hash[]);

/**
 * # Internal
 */

forward @SSI_AsyncBCryptHashed(playerid, AsyncTask:asyncTask);
forward @SSI_AsyncBCryptChecked(playerid, bool:match, AsyncTask:asyncTask);

static stock bool:SSI_BCryptIsHashInternal(const hash[]) {
    new
        digit
    ;

    if (strlen(hash) != 60) {
        return false;
    }

    if (hash[0] != '$') {
        return false;
    }

    if (hash[1] != '2') {
        return false;
    }

    if (hash[3] != '$') {
        return false;
    }

    if (hash[6] != '$') {
        return false;
    }

    switch (hash[2]) {
        case 'a', 'b', 'x', 'y': {}
        default: {
            return false;
        }
    }

    if (!('0' <= hash[4] <= '3')) {
        return false;
    }

    if (!('0' <= hash[5] <= '9')) {
        return false;
    }

    for (new i = 7; i != 60; ++i) {
        for (digit = 0; digit != 64 && SSI@bcryptDigit[digit] != hash[i]; ++digit) {}

        if (digit == 64) {
            return false;
        }

        if (i == 28 && digit % 16 != 0) {
            return false;
        }
    }

    return digit % 4 == 0;
}

/**
 * # External
 */

stock AsyncTask:BCrypt_HashAsync(const input[], cost = BCRYPT_COST) {
    new const
        AsyncTask:asyncTask = AsyncTask_New(true)
    ;

    if (asyncTask == INVALID_ASYNC_TASK) {
        return INVALID_ASYNC_TASK;
    }

    if (!(4 <= cost <= 31)) {
        AsyncTask_SetResult(asyncTask, 0);

        return asyncTask;
    }

    if (!bcrypt_hash(0, "@SSI_AsyncBCryptHashed", input, cost, "i", _:asyncTask)) {
        AsyncTask_SetResult(asyncTask, 0);
    }

    return asyncTask;
}

stock AsyncTask:BCrypt_CheckAsync(const input[], const hash[]) {
    new const
        AsyncTask:asyncTask = AsyncTask_New(true)
    ;

    if (asyncTask == INVALID_ASYNC_TASK) {
        return INVALID_ASYNC_TASK;
    }

    if (!SSI_BCryptIsHashInternal(hash)) {
        AsyncTask_SetResult(asyncTask, 0);

        return asyncTask;
    }

    if (!bcrypt_verify(0, "@SSI_AsyncBCryptChecked", input, hash, "i", _:asyncTask)) {
        AsyncTask_SetResult(asyncTask, 0);
    }

    return asyncTask;
}

/**
 * # Calls
 */

public @SSI_AsyncBCryptHashed(playerid, AsyncTask:asyncTask) {
    #pragma unused playerid

    new
        hash[BCRYPT_HASH_LENGTH]
    ;

    bcrypt_get_hash(hash);

    if (!AsyncTask_SetResultString(asyncTask, hash)) {
        AsyncTask_SetResult(asyncTask, 0);
    }

    return 1;
}

public @SSI_AsyncBCryptChecked(playerid, bool:match, AsyncTask:asyncTask) {
    #pragma unused playerid

    AsyncTask_SetResult(asyncTask, _:match);

    return 1;
}
