#if defined _INC_SSI_EXTRA_ASYNC_ARGON2
    #endinput
#endif
#define _INC_SSI_EXTRA_ASYNC_ARGON2

#include <SSI\server>
#include <async_crypto>
#include <SSI\async>

/**
 * Passwords hashed and checked with Argon2id through the async_crypto plugin,
 * waited for with `await`:
 *
 *     #include <SSI_Extra\async-argon2>
 *
 *     Register(playerid, const password[]) {
 *         new
 *             hash[SSI_ARGON2_HASH_LENGTH]
 *         ;
 *
 *         new const
 *             hashed = await_str(hash)<playerid> Argon2_HashAsync(password)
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
 *             match = await<playerid> Argon2_CheckAsync(password, hash)
 *         ;
 *
 *         if (match) {
 *             SpawnPlayer(playerid);
 *         }
 *     }
 *
 * - The work runs on the threads of the plugin, and the function goes on in the
 *   main one.
 * - A hash is the string of its async task, read by `await_str`, and the
 *   `await` gives its first character. `0` is a hash that could not be made.
 * - A check gives `1` when the password matches and `0` when it does not or
 *   could not be checked, so a failure never lets a password in.
 * - A hash keeps the costs it was made with, so a check costs what its hash
 *   cost, whatever the defaults are now.
 * - The defaults are the least OWASP recommends for Argon2id: 19 MiB, two
 *   passes, one lane. A login takes about 100 ms with them, against 235 ms
 *   with bcrypt at cost 12 and 450 ms with the plugin's own 64 MiB and three
 *   passes.
 */

/**
 * # Header
 */

#if !defined SSI_ARGON2_MEMORY
    #define SSI_ARGON2_MEMORY (19456)
#endif

#if !defined SSI_ARGON2_ITERATIONS
    #define SSI_ARGON2_ITERATIONS (2)
#endif

#if !defined SSI_ARGON2_PARALLELISM
    #define SSI_ARGON2_PARALLELISM (1)
#endif

#if !defined SSI_ARGON2_LENGTH
    #define SSI_ARGON2_LENGTH (32)
#endif

#if !defined SSI_ARGON2_HASH_LENGTH
    #define SSI_ARGON2_HASH_LENGTH (128)
#endif

#if !defined SSI_ARGON2_PENDING
    #define SSI_ARGON2_PENDING (256)
#endif

#if SSI_ASYNC_ARRAY_CELLS < SSI_ARGON2_HASH_LENGTH
    #error SSI_ASYNC_ARRAY_CELLS is below SSI_ARGON2_HASH_LENGTH, so a hash does not fit an async task.
#endif

static stock
    AsyncTask:SSI@argon2[SSI_ARGON2_PENDING],
    SSI@argon2Request[SSI_ARGON2_PENDING]
;

/**
 * # Functions
 */

/**
 * @brief      Hash a password, and give the async task of the hash.
 *
 * @param      password     The password.
 * @param      memory       Memory, in KiB, from `8192` to `1048576`.
 * @param      iterations   Passes, from `1` to `16`.
 * @param      parallelism  Lanes, from `1` to `8`.
 * @param      length       Bytes of the hash, from `16` to `128`.
 *
 * @return     - the async task, made once, that gets the hash as its string,
 *               `0` when:
 *                 + the plugin failed, refused the costs or its queue is full
 *                 + `SSI_ARGON2_PENDING` requests already wait
 *             - `INVALID_ASYNC_TASK` when `MAX_ASYNC_TASKS` exist
 */
forward AsyncTask:Argon2_HashAsync(const password[], memory = SSI_ARGON2_MEMORY, iterations = SSI_ARGON2_ITERATIONS, parallelism = SSI_ARGON2_PARALLELISM, length = SSI_ARGON2_LENGTH);

/**
 * @brief      Check a password against a hash, and give the async task of the
 *             answer.
 *
 * @param      password  The password.
 * @param      hash      The hash.
 *
 * @return     - the async task, made once, that gets `1` when they match and
 *               `0` when they do not, or for the reasons of `Argon2_HashAsync`
 *             - `INVALID_ASYNC_TASK` when `MAX_ASYNC_TASKS` exist
 */
forward AsyncTask:Argon2_CheckAsync(const password[], const hash[]);

/**
 * # Internal
 */

forward @SSI_AsyncArgon2Hashed(requestid, status, const result[]);
forward @SSI_AsyncArgon2Checked(requestid, status, const result[]);

static stock SSI_Argon2WaitInternal(requestid, AsyncTask:asyncTask) {
    new const
        slot = requestid % SSI_ARGON2_PENDING
    ;

    if (requestid <= 0) {
        AsyncTask_SetResult(asyncTask, 0);

        return;
    }

    if (SSI@argon2Request[slot] != 0) {
        AsyncTask_SetResult(asyncTask, 0);

        return;
    }

    SSI@argon2[slot]        = asyncTask;
    SSI@argon2Request[slot] = requestid;
}

static stock AsyncTask:SSI_Argon2TakeInternal(requestid) {
    new const
        slot = requestid % SSI_ARGON2_PENDING
    ;

    if (SSI@argon2Request[slot] != requestid) {
        return INVALID_ASYNC_TASK;
    }

    SSI@argon2Request[slot] = 0;

    return SSI@argon2[slot];
}

/**
 * # External
 */

stock AsyncTask:Argon2_HashAsync(const password[], memory = SSI_ARGON2_MEMORY, iterations = SSI_ARGON2_ITERATIONS, parallelism = SSI_ARGON2_PARALLELISM, length = SSI_ARGON2_LENGTH) {
    new const
        AsyncTask:asyncTask = AsyncTask_New(true)
    ;

    if (asyncTask == INVALID_ASYNC_TASK) {
        return INVALID_ASYNC_TASK;
    }

    SSI_Argon2WaitInternal(Crypto_Argon2Hash(password, "@SSI_AsyncArgon2Hashed", memory, iterations, parallelism, length), asyncTask);

    return asyncTask;
}

stock AsyncTask:Argon2_CheckAsync(const password[], const hash[]) {
    new const
        AsyncTask:asyncTask = AsyncTask_New(true)
    ;

    if (asyncTask == INVALID_ASYNC_TASK) {
        return INVALID_ASYNC_TASK;
    }

    SSI_Argon2WaitInternal(Crypto_Argon2Verify(password, hash, "@SSI_AsyncArgon2Checked"), asyncTask);

    return asyncTask;
}

/**
 * # Calls
 */

public @SSI_AsyncArgon2Hashed(requestid, status, const result[]) {
    new const
        AsyncTask:asyncTask = SSI_Argon2TakeInternal(requestid)
    ;

    if (status != CRYPTO_STATUS_OK || !AsyncTask_SetResultString(asyncTask, result)) {
        AsyncTask_SetResult(asyncTask, 0);
    }

    return 1;
}

public @SSI_AsyncArgon2Checked(requestid, status, const result[]) {
    AsyncTask_SetResult(SSI_Argon2TakeInternal(requestid), _:(status == CRYPTO_STATUS_OK && result[0] == '1'));

    return 1;
}
