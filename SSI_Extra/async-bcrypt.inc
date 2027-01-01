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
 *         if (!await_str(hash)<playerid> BCrypt_HashAsync(password)) {
 *             return;
 *         }
 *
 *         SavePassword(playerid, hash);
 *     }
 *
 *     Login(playerid, const password[], const hash[]) {
 *         if (await<playerid> BCrypt_CheckAsync(password, hash)) {
 *             SpawnPlayer(playerid);
 *         }
 *     }
 *
 * - The work runs on another thread, and the function goes on in the main one.
 * - A hash is the string of its promise, read by `await_str`, and the `await`
 *   gives its first character. `0` is a hash that could not be made.
 * - A check gives `1` when the text matches and `0` when it does not or could
 *   not be checked, so a failure never lets a password in.
 * - The plugin never answers a hash or a cost it cannot read. Both are looked at
 *   here first and get `0` at once, so the function always goes on.
 */

/**
 * # Header
 */

#if SSI_ASYNC_ARRAY_CELLS < BCRYPT_HASH_LENGTH
    #error SSI_ASYNC_ARRAY_CELLS is below BCRYPT_HASH_LENGTH, so a hash does not fit a promise.
#endif

static stock const SSI@bcryptDigit[] = "./ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";

/**
 * # Functions
 */

/**
 * @brief      Hash a text, and give the promise of the hash.
 *
 * @param      input  The text.
 * @param      cost   The work factor, from `4` to `31`.
 *
 * @return     - the promise, made once, that gets the hash as its string, `0`
 *               without, as with a cost out of range
 *             - `INVALID_PROMISE` when `MAX_PROMISES` exist
 */
forward Promise:BCrypt_HashAsync(const input[], cost = BCRYPT_COST);

/**
 * @brief      Check a text against a hash, and give the promise of the answer.
 *
 * @param      input  The text.
 * @param      hash   The hash.
 *
 * @return     - the promise, made once, that gets `1` when they match and `0`
 *               when they do not or `hash` is not a hash of bcrypt
 *             - `INVALID_PROMISE` when `MAX_PROMISES` exist
 */
forward Promise:BCrypt_CheckAsync(const input[], const hash[]);

/**
 * # Internal
 */

forward @SSI_AsyncBCryptHashed(playerid, Promise:promise);
forward @SSI_AsyncBCryptChecked(playerid, bool:match, Promise:promise);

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

stock Promise:BCrypt_HashAsync(const input[], cost = BCRYPT_COST) {
    new const
        Promise:promise = Promise_New(true)
    ;

    if (promise == INVALID_PROMISE) {
        return INVALID_PROMISE;
    }

    if (!(4 <= cost <= 31)) {
        Promise_SetResult(promise, 0);

        return promise;
    }

    if (!bcrypt_hash(0, "@SSI_AsyncBCryptHashed", input, cost, "i", _:promise)) {
        Promise_SetResult(promise, 0);
    }

    return promise;
}

stock Promise:BCrypt_CheckAsync(const input[], const hash[]) {
    new const
        Promise:promise = Promise_New(true)
    ;

    if (promise == INVALID_PROMISE) {
        return INVALID_PROMISE;
    }

    if (!SSI_BCryptIsHashInternal(hash)) {
        Promise_SetResult(promise, 0);

        return promise;
    }

    if (!bcrypt_verify(0, "@SSI_AsyncBCryptChecked", input, hash, "i", _:promise)) {
        Promise_SetResult(promise, 0);
    }

    return promise;
}

/**
 * # Calls
 */

public @SSI_AsyncBCryptHashed(playerid, Promise:promise) {
    #pragma unused playerid

    new
        hash[BCRYPT_HASH_LENGTH]
    ;

    bcrypt_get_hash(hash);

    if (!Promise_SetResultString(promise, hash)) {
        Promise_SetResult(promise, 0);
    }

    return 1;
}

public @SSI_AsyncBCryptChecked(playerid, bool:match, Promise:promise) {
    #pragma unused playerid

    Promise_SetResult(promise, _:match);

    return 1;
}
