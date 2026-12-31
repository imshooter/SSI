#if defined _INC_SSI_ASYNC
    #endinput
#endif
#define _INC_SSI_ASYNC

#include <open.mp>
#include <SSI\amx>
#include <SSI\collection>
#include <SSI\hooks>

/**
 * Promises, the tasks of PawnPlus without a plugin: values that arrive later,
 * and functions that wait for them in the middle of their code:
 *
 *     Countdown(playerid) {
 *         for (new i = 3; i != 0; --i) {
 *             GameTextForPlayer(playerid, "%i", 1000, 4, i);
 *             await<playerid> Promise_Ms(1000);
 *         }
 *
 *         GameTextForPlayer(playerid, "Go!", 1000, 4);
 *     }
 *
 * - `await` gives the result of a promise. While the promise has none, the
 *   function is saved with its arguments and locals and returns, so its caller
 *   and the server go on. When the result comes, it goes on from the `await`.
 * - `SSI_Extra\async-dialog` and `SSI_Extra\async-mysql` give promises for
 *   dialogs and queries, and `Promise_Ms` one for some time. `Promise_New`
 *   makes one that your code finishes with `Promise_SetResult`.
 * - A function declared `async` is waited for too. It gives its caller a
 *   promise, and `return async` gives that promise its result:
 *
 *         async Promise:LoadMoney(accountid) {
 *             if (await MySQL_ThreadedQueryAsync(gDatabase, "SELECT ... %i", accountid) != 0) {
 *                 return async 0;
 *             }
 *
 *             return async GetMoneyFromCache();
 *         }
 *
 *         GivePlayerMoney(playerid, await LoadMoney(gAccountID[playerid]));
 *
 * - Any other function returns `0` to its caller when it waits, or the value
 *   given to `Promise_Yield` before the `await`.
 * - `await<owner>` gives the promise an owner, as `EBC` gives one to an inline:
 *   when the player leaves or the vehicle is destroyed, the function never goes
 *   on. The owner is written without spaces, and `Promise_Own` gives one to a
 *   promise waited for later.
 * - `await_str(name)` and `await_arr(cells)` fill a local or a global with the
 *   string or the array of a promise, which gets it from
 *   `Promise_SetResultString`, `Promise_SetResultArray`, `return async_string`
 *   or `return async_array`:
 *
 *         new
 *             name[MAX_PLAYER_NAME + 1]
 *         ;
 *
 *         await_str(name) FetchCharacterName(characterid);
 *
 * - `Promise_All` waits for several promises at the same time, and
 *   `Promise_Any` for the first of them, as a timeout:
 *
 *         await Promise_All(LoadHouses(), LoadVehicles(), LoadBusinesses());
 *
 * - A promise made once, as those of `async` functions, is deleted when its
 *   result is taken, or at the end of the server tick when nobody takes it.
 *   `Promise_Keep` keeps one.
 * - `SSI_Extra\async-pawnplus` makes promises of the tasks of PawnPlus, in a
 *   script that has both.
 *
 * What to watch for:
 *
 * - Arguments passed by reference, and arrays passed as arguments, are memory
 *   of the caller, which is gone after an `await`. Copy them to a local first.
 * - `await` goes in a declaration, an assignment, a condition, a `return` or
 *   the last argument of a call. With arguments after it, as in
 *   `Foo(await F(), text)`, or in a function with `...`, it stops the callback
 *   with an error: put it in a variable first.
 * - `await` takes a call, and `Promise_Await` a promise in a variable. A string
 *   with a quote or a bracket and no pair, as `"it's"`, does not compile in the
 *   call of an `await`: put it in a variable first, or the call in
 *   `Promise_Await`.
 * - A function holds at most `SSI_ASYNC_CELLS` cells of arguments and locals
 *   while it waits.
 */

/**
 * # Header
 */

#if !defined MAX_PROMISES
    #define MAX_PROMISES (PromiseSlot:1024)
#endif

#if !defined MAX_PROMISE_WAITS
    #define MAX_PROMISE_WAITS (256)
#endif

#if !defined SSI_ASYNC_OWNER_GROUPS
    #define SSI_ASYNC_OWNER_GROUPS (64)
#endif

#if !defined SSI_ASYNC_CELLS
    #define SSI_ASYNC_CELLS (256)
#endif

/**
 * Places of `await` whose code after the call is remembered, a power of two.
 */
#if !defined SSI_ASYNC_SITES
    #define SSI_ASYNC_SITES (256)
#endif

/**
 * Results kept as arrays at the same time, and the cells of each.
 */
#if !defined SSI_ASYNC_ARRAYS
    #define SSI_ASYNC_ARRAYS (32)
#endif

#if !defined SSI_ASYNC_ARRAY_CELLS
    #define SSI_ASYNC_ARRAY_CELLS (256)
#endif

/**
 * Links from promises to the `Promise_All` and `Promise_Any` that wait for
 * them.
 */
#if !defined SSI_ASYNC_LINKS
    #define SSI_ASYNC_LINKS (256)
#endif

#define INVALID_PROMISE (Promise:-1)
#define INVALID_PROMISE_SLOT (PromiseSlot:-1)

/**
 * The first local of an async function until its first `await`. That `await`
 * puts the promise of the call in its place.
 */
#define SSI_ASYNC_FRESH (Promise:-0x5A5C17A5)

/**
 * The ticket of a promise holds its slot plus `MAX_PROMISES` times a generation
 * from `1`, and the negative of the last one while the slot is free. The waits
 * of a promise and the promises of an owner group are lists, each one plus `1`
 * so that `0` is none, and a free slot keeps every field but the ticket as a
 * new promise needs it.
 */
static enum E_PROMISE_DATA {
    E_PROMISE_TICKET,
    E_PROMISE_RESULT,
    bool:E_PROMISE_DONE,
    bool:E_PROMISE_ONCE,
    bool:E_PROMISE_LOOSE,
    bool:E_PROMISE_OWNED,
    E_PROMISE_FIRST,
    E_PROMISE_LAST,
    E_PROMISE_OWNER,
    E_PROMISE_OWNER_TAG,
    E_PROMISE_OWNER_PREV,
    E_PROMISE_OWNER_NEXT,
    E_PROMISE_ARRAY,
    E_PROMISE_ARRAY_SIZE,
    bool:E_PROMISE_STRING,
    E_PROMISE_LINKS,
    E_PROMISE_REMAINING,
    E_PROMISE_HELD,
    bool:E_PROMISE_ANY
};

static enum E_PROMISE_WAIT_DATA {
    E_PROMISE_WAIT_NEXT,
    E_PROMISE_WAIT_RETURN,
    E_PROMISE_WAIT_LOCALS,
    E_PROMISE_WAIT_ARGS,
    E_PROMISE_WAIT_BELOW,
    E_PROMISE_WAIT_ADDRESS,
    E_PROMISE_WAIT_OUTPUT,
    E_PROMISE_WAIT_OUTPUT_SIZE,
    bool:E_PROMISE_WAIT_IN_FRAME
};

/**
 * A link of a promise to the `Promise_All` or `Promise_Any` waiting for it, or
 * of a `Promise_All` to a promise done that it holds.
 */
static enum E_PROMISE_LINK_DATA {
    E_PROMISE_LINK_NEXT,
    Promise:E_PROMISE_LINK_TARGET,
    E_PROMISE_LINK_INDEX,
    bool:E_PROMISE_LINK_HOLD
};

static enum E_PROMISE_SITE_DATA {
    E_PROMISE_SITE_RETURN,
    E_PROMISE_SITE_ADDRESS
};

static stock
    SSI@asyncPromise[MAX_PROMISES][E_PROMISE_DATA],
    SSI@asyncWait[MAX_PROMISE_WAITS][E_PROMISE_WAIT_DATA],
    SSI@asyncImage[MAX_PROMISE_WAITS][SSI_ASYNC_CELLS],
    SSI@asyncSite[SSI_ASYNC_SITES][E_PROMISE_SITE_DATA],
    SSI@asyncArray[SSI_ASYNC_ARRAYS][SSI_ASYNC_ARRAY_CELLS],
    SSI@asyncArrayFree[SSI_ASYNC_ARRAYS],
    SSI@asyncLink[SSI_ASYNC_LINKS][E_PROMISE_LINK_DATA],
    SSI@asyncLinkFree[SSI_ASYNC_LINKS],
    PromiseSlot:SSI@asyncFree[_:MAX_PROMISES],
    SSI@asyncWaitFree[MAX_PROMISE_WAITS],
    SSI@asyncOwnerHead[SSI_ASYNC_OWNER_GROUPS],
    SSI@asyncFreeCount,
    SSI@asyncWaitFreeCount,
    SSI@asyncArrayFreeCount,
    SSI@asyncLinkFreeCount,
    SSI@asyncPromiseHigh,
    SSI@asyncWaitHigh,
    SSI@asyncArrayHigh,
    SSI@asyncLinkHigh
;

static stock
    Collection:PromiseLoose<MAX_PROMISES>
;

#define PromiseLoose:SSI@tag PromiseSlot:

/**
 * Byte offsets and limits for the assembly of `Promise_New`,
 * `Promise_SetResult`, `Promise_Await` and the resume. A slot row is found
 * through the first dimension of its array, the ticket, the next wait and the
 * return of a site are the first cell of their row.
 */
static enum {
    SSI_ASYNC_PROMISES        = _:MAX_PROMISES,
    SSI_ASYNC_WAITS           = MAX_PROMISE_WAITS,
    SSI_ASYNC_TICKET_LIMIT    = cellmax - _:MAX_PROMISES,
    SSI_ASYNC_SPAN_MAX        = SSI_ASYNC_CELLS * 4,
    SSI_ASYNC_SITE_MASK       = SSI_ASYNC_SITES - 1,
    SSI_ASYNC_FRESH_CELL      = _:SSI_ASYNC_FRESH,
    SSI_ASYNC_RESULT_AT       = _:E_PROMISE_RESULT * 4,
    SSI_ASYNC_DONE_AT         = _:E_PROMISE_DONE * 4,
    SSI_ASYNC_ONCE_AT         = _:E_PROMISE_ONCE * 4,
    SSI_ASYNC_OWNED_AT        = _:E_PROMISE_OWNED * 4,
    SSI_ASYNC_FIRST_AT        = _:E_PROMISE_FIRST * 4,
    SSI_ASYNC_LAST_AT         = _:E_PROMISE_LAST * 4,
    SSI_ASYNC_ARRAY_AT        = _:E_PROMISE_ARRAY * 4,
    SSI_ASYNC_LINKS_AT        = _:E_PROMISE_LINKS * 4,
    SSI_ASYNC_RETURN_AT       = _:E_PROMISE_WAIT_RETURN * 4,
    SSI_ASYNC_LOCALS_AT       = _:E_PROMISE_WAIT_LOCALS * 4,
    SSI_ASYNC_ARGS_AT         = _:E_PROMISE_WAIT_ARGS * 4,
    SSI_ASYNC_BELOW_AT        = _:E_PROMISE_WAIT_BELOW * 4,
    SSI_ASYNC_ADDRESS_AT      = _:E_PROMISE_WAIT_ADDRESS * 4,
    SSI_ASYNC_OUTPUT_SIZE_AT  = _:E_PROMISE_WAIT_OUTPUT_SIZE * 4,
    SSI_ASYNC_SITE_ADDRESS_AT = _:E_PROMISE_SITE_ADDRESS * 4
};

#assert _:E_PROMISE_TICKET == 0
#assert _:E_PROMISE_WAIT_NEXT == 0
#assert _:E_PROMISE_SITE_RETURN == 0

static stock
    bool:SSI@asyncSweeping,
    SSI@asyncYield,
    SSI@asyncPatchSave,
    SSI@asyncPatchResume,
    SSI@asyncJumpReturn,
    SSI@asyncJumpLocals,
    SSI@asyncJumpResult,
    Promise:SSI@asyncOutputPromise,
    SSI@asyncOutput,
    SSI@asyncOutputSize,
    PromiseSlot:SSI@asyncResumeSlot
;

/**
 * # Functions
 */

/**
 * @brief      Make a promise, not done yet.
 *
 * A promise made once is deleted when a function takes its result: the
 * functions waiting for it when it gets the result, or the first `await` after.
 *
 * @param      once  Whether it is deleted once its result is taken.
 *
 * @return     - the promise
 *             - `INVALID_PROMISE` when `MAX_PROMISES` exist
 */
forward Promise:Promise_New(bool:once = false);

/**
 * With its own syntax, PawnPlus has macros of the same names, which these
 * replace.
 */
#if defined _PawnPlus_included
    #pragma warning push
    #pragma warning disable 201
#endif

/**
 * @brief      Declare a function that gives a promise: the promise of the call
 *             at its first `await`, or a promise done already when it returns
 *             first.
 *
 *     async Promise:LoadMoney(playerid) {
 *         return async 0;
 *     }
 *
 * The end of the function gives the promise the result `0`.
 */
#define async%9\32;%0(%1) %0(%1) for (new Promise:SSI@self = SSI_ASYNC_FRESH; ; SSI@Async_End(SSI@self))

/**
 * @brief      Give the promise of an async function its result, and return.
 *             `async_string` gives it a string and `async_array` an array, as
 *             `Promise_SetResultString` and `Promise_SetResultArray` do.
 *
 *     return async money;
 *     return async_string name;
 */
#define return%8\32;async%9\32;%0; return SSI@AsyncReturn%9_(SSI@self,%0);
#define SSI@AsyncReturn_(%0,%1) SSI@Async_Return(%0,_:(%1))
#define SSI@AsyncReturn_string_(%0,%1) SSI@Async_ReturnString(%0,%1)
#define SSI@AsyncReturn_array_(%0,%1) SSI@Async_ReturnArray(%0,%1)

/**
 * @brief      Give a promise its result, and go on with every function waiting
 *             for it, in the order they started waiting.
 *
 * @param      promise  The promise.
 * @param      result   Its result.
 *
 * @return     - `true` the promise is done
 *             - `false` it is not a promise, or it was done already
 */
forward bool:Promise_SetResult(Promise:promise, {_, bool, Float}:result);

/**
 * @brief      Give a promise an array as its result, and go on with every
 *             function waiting for it. The result in a cell is its first cell,
 *             as in PawnPlus.
 *
 * @param      promise  The promise.
 * @param      result   The array, of at most `SSI_ASYNC_ARRAY_CELLS` cells.
 * @param      size     Cells of `result`.
 *
 * @return     - `true` the promise is done
 *             - `false` it is not a promise, it was done already, the array is
 *               too long or `SSI_ASYNC_ARRAYS` are kept
 */
forward bool:Promise_SetResultArray(Promise:promise, const {_, bool, Float}:result[], size = sizeof (result));

/**
 * @brief      Give a promise a string as its result, and go on with every
 *             function waiting for it. The result in a cell is its first
 *             character, as in PawnPlus.
 *
 * @param      promise  The promise.
 * @param      result   The string, packed or not, shorter than
 *                      `SSI_ASYNC_ARRAY_CELLS`.
 *
 * @return     - `true` the promise is done
 *             - `false` it is not a promise, it was done already, the string is
 *               too long or `SSI_ASYNC_ARRAYS` are kept
 */
forward bool:Promise_SetResultString(Promise:promise, const result[]);

/**
 * @brief      The string or the array a promise that is done has as its result.
 *             A string is cut to fit and ends in `EOS`.
 *
 * @param      promise  The promise.
 * @param      output   Array for it.
 * @param      size     Size of `output`.
 *
 * @return     - the length of the string or the cells of the array written
 *             - `0` it is not done, or has neither
 */
forward Promise_GetResultArray(Promise:promise, {_, bool, Float}:output[], size = sizeof (output));

/**
 * @brief      `Promise_GetResultArray` for a string, as PawnPlus has both.
 *
 * @param      promise  The promise.
 * @param      output   Array for it.
 * @param      size     Size of `output`.
 *
 * @return     - the length of the string or the cells of the array written
 *             - `0` it is not done, or has neither
 */
forward Promise_GetResultString(Promise:promise, output[], size = sizeof (output));

/**
 * @brief      Wait for a promise in the function this is written in.
 *
 * A promise that is done gives its result at once. Otherwise the function is
 * saved and returns, and goes on from here once the promise has its result.
 * Waiting for something that is not a promise, as `INVALID_PROMISE` when
 * `MAX_PROMISES` exist, stops the callback with an error, as the other refusals
 * do.
 *
 * @param      promise  The promise.
 *
 * @return     - the result of the promise
 */
forward Promise_Await(Promise:promise);

/**
 * @brief      Wait for the promise of a call in the function this is written
 *             in, with an owner between angle brackets or none.
 *
 *     new const
 *         money = await LoadMoney(accountid)
 *     ;
 *
 *     await<playerid> Promise_Ms(500);
 *
 * It is `Promise_Await` of the call, with `Promise_Own` when there is an owner.
 */
#define await%9\32;%0(%1) Promise_Await(SSI@AwaitOwner%9_(%0(%1)))
#define SSI@AwaitOwner_(%0) %0
#define SSI@AwaitOwner<%0>_(%1) Promise_Own(%0,%1)

/**
 * @brief      `await` that also fills an array with the string or the array the
 *             promise gets when the function goes on, as in PawnPlus.
 *
 *     new
 *         name[MAX_PLAYER_NAME + 1]
 *     ;
 *
 *     await_str(name) FetchCharacterName(characterid);
 *     await_arr(scores)<playerid> FetchScores(playerid);
 *
 * The array is a local of the function that waits or a global, and an owner
 * goes after it as for `await`. The promise knows whether it got a string, cut
 * to fit and ended in `EOS`, or cells, so `await_str` and `await_arr` do the
 * same. The `await` gives the result in a cell, the first cell of the array or
 * the first character of the string, as `task_await` does in PawnPlus.
 */
#define await_arr(%0)%9\32;%1(%2) Promise_AwaitArray(SSI@AwaitOwner%9_(%1(%2)),%0)
#define await_str(%0)%9\32;%1(%2) Promise_AwaitString(SSI@AwaitOwner%9_(%1(%2)),%0)

#if defined _PawnPlus_included
    #pragma warning pop
#endif

/**
 * @brief      `Promise_Await` that fills an array with the string or the array
 *             the promise gets.
 *
 * @param      promise  The promise.
 * @param      output   A local of the function that waits, or a global.
 *
 * @return     - the result of the promise
 */
forward Promise_AwaitArray(Promise:promise, {_, bool, Float}:output[]);
#define Promise_AwaitArray(%0,%1) Promise_Await(SSI@Async_Output(%0,%1,sizeof(%1)))

/**
 * @brief      `Promise_AwaitArray` for a string, as PawnPlus has both.
 *
 * @param      promise  The promise.
 * @param      output   A local of the function that waits, or a global.
 *
 * @return     - the result of the promise
 */
forward Promise_AwaitString(Promise:promise, output[]);
#define Promise_AwaitString(%0,%1) Promise_Await(SSI@Async_Output(%0,%1,sizeof(%1)))

/**
 * @brief      Set what the next `await` returns to the caller of its function
 *             when it waits. An async function gives its promise instead.
 *
 * @param      value  The value, `0` when this is not called.
 */
forward Promise_Yield({_, bool, Float}:value);

/**
 * @brief      Keep a promise made once, so it stays until `Promise_Delete`.
 *
 * @param      promise  The promise.
 *
 * @return     - `true` it is kept
 *             - `false` it is not a promise
 */
forward bool:Promise_Keep(Promise:promise);

/**
 * @brief      Give a promise an owner: the promise is deleted, and the
 *             functions waiting for it never go on, when the owner goes.
 *
 * The tag of the owner tells what it is. Without one it is a player, gone when
 * they leave. `Vehicle:`, `Object:` and `Pickup:` go with `DestroyVehicle`,
 * `DestroyObject` and `DestroyPickup`. With the streamer included before this
 * file and `STREAMER_ENABLE_TAGS`, its items are owners too: `DynamicObject:`,
 * `DynamicArea:` and the rest go with their `DestroyDynamic*`,
 * `DestroyAllDynamic*` and `Streamer_DestroyAllItems`. A library with a tag of
 * its own calls `Promise_FreeOwned` when it destroys one.
 *
 * @param      owner    The owner, as `EBC` takes it.
 * @param      promise  The promise.
 *
 * @return     - the promise
 */
forward Promise:Promise_Own(owner, Promise:promise);
#define Promise_Own(%0,%1) SSI@Async_Own(_:(%0),tagof(%0),%1)
#define SSI@Async_Own(_:(%0:%1),%2,%3) SSI@Async_Own(_:%0:(%1),tagof(%0:),%3)

/**
 * @brief      Delete every promise of an owner, as when it is destroyed. A
 *             library calls it for the owners of its own tag.
 *
 * @param      owner  The owner, as `Promise_Own` takes it.
 *
 * @return     - how many were deleted
 */
forward Promise_FreeOwned(owner);
#define Promise_FreeOwned(%0) SSI@Async_FreeOwned(_:(%0),tagof(%0))
#define SSI@Async_FreeOwned(_:(%0:%1),%2) SSI@Async_FreeOwned(_:%0:(%1),tagof(%0:))

/**
 * @brief      Make a promise, made once, that gets the result `0` after some
 *             time.
 *
 * @param      interval  Milliseconds.
 *
 * @return     - the promise
 *             - `INVALID_PROMISE` when `MAX_PROMISES` exist
 */
forward Promise:Promise_Ms(interval);

/**
 * @brief      Wait some time in the function this is written in.
 *
 * @param      interval  Milliseconds.
 */
forward Promise_Wait(interval);
#define Promise_Wait(%0) Promise_Await(Promise_Ms(%0))

/**
 * @brief      A promise that gets its result when every promise given has one,
 *             so several run at the same time and a function goes on after all.
 *
 *     await Promise_All(LoadRanks(), LoadMembers(), LoadBanks());
 *
 * The `Promise_All` holds the promises made once that are done, so each result
 * is read with `Promise_Result` after the `await` until the function waits
 * again. A promise deleted before it gets a result deletes the `Promise_All`
 * too, so the functions waiting for it never go on, as for the promise. A value
 * that is not a promise fails as for `Promise_Await`.
 *
 * @param      ...  The promises.
 *
 * @return     - the promise, made once, that gets `0`
 *             - `INVALID_PROMISE` when `MAX_PROMISES` exist
 */
forward Promise:Promise_All(Promise:...);

/**
 * @brief      A promise that gets its result when the first of the promises
 *             given has one: the place of that promise among them, from `0`.
 *
 *     switch (await Promise_Any(Dialog_ShowInputAsync(playerid, "Code", "Write it:", "OK"), Promise_Ms(30000))) {
 *         case 0: {
 *             // answered
 *         }
 *         case 1: {
 *             // thirty seconds went by
 *         }
 *     }
 *
 * Results stay readable as for `Promise_All`, and a promise done already ends
 * it at once. The `Promise_Any` is deleted when every promise given is.
 *
 * @param      ...  The promises.
 *
 * @return     - the promise, made once, that gets the place of the first
 *               promise done, `-1` when none was given
 *             - `INVALID_PROMISE` when `MAX_PROMISES` exist
 */
forward Promise:Promise_Any(Promise:...);

/**
 * @brief      Whether a promise exists.
 *
 * @param      promise  The promise.
 */
forward bool:Promise_IsValid(Promise:promise);

/**
 * @brief      Whether a promise has its result.
 *
 * @param      promise  The promise.
 */
forward bool:Promise_IsDone(Promise:promise);

/**
 * @brief      The result of a promise that is done.
 *
 * @param      promise  The promise.
 *
 * @return     - the result
 *             - `0` when it is not done, or not a promise
 */
forward Promise_Result(Promise:promise);

/**
 * @brief      Delete a promise. The functions waiting for it never go on.
 *
 * @param      promise  The promise.
 *
 * @return     - `true` it was deleted
 *             - `false` it is not a promise
 */
forward bool:Promise_Delete(Promise:promise);

/**
 * @brief      How many promises exist.
 */
forward Promise_Count();

/**
 * @brief      How many functions are waiting for a promise.
 */
forward Promise_Waiting();

/**
 * # Internal
 */

forward @SSI_AsyncTimer(Promise:promise);
forward @SSI_AsyncSweep();

static stock PromiseSlot:SSI_AsyncSlotInternal(Promise:promise) {
    if (_:promise < _:MAX_PROMISES) {
        return INVALID_PROMISE_SLOT;
    }

    new const
        PromiseSlot:slot = PromiseSlot:(_:promise % _:MAX_PROMISES)
    ;

    if (SSI@asyncPromise[slot][E_PROMISE_TICKET] != _:promise) {
        return INVALID_PROMISE_SLOT;
    }

    return slot;
}

static stock SSI_AsyncUnownInternal(PromiseSlot:slot) {
    new const
        prev = SSI@asyncPromise[slot][E_PROMISE_OWNER_PREV],
        next = SSI@asyncPromise[slot][E_PROMISE_OWNER_NEXT]
    ;

    if (prev == 0) {
        SSI@asyncOwnerHead[(SSI@asyncPromise[slot][E_PROMISE_OWNER] ^ SSI@asyncPromise[slot][E_PROMISE_OWNER_TAG]) & (SSI_ASYNC_OWNER_GROUPS - 1)] = next;
    } else {
        SSI@asyncPromise[PromiseSlot:(prev - 1)][E_PROMISE_OWNER_NEXT] = next;
    }

    if (next != 0) {
        SSI@asyncPromise[PromiseSlot:(next - 1)][E_PROMISE_OWNER_PREV] = prev;
    }

    SSI@asyncPromise[slot][E_PROMISE_OWNED] = false;
}

static stock SSI_AsyncFreeInternal(PromiseSlot:slot) {
    if (SSI@asyncPromise[slot][E_PROMISE_OWNED]) {
        SSI_AsyncUnownInternal(slot);
    }

    if (SSI@asyncPromise[slot][E_PROMISE_LOOSE]) {
        SSI@asyncPromise[slot][E_PROMISE_LOOSE] = false;
        Collection_Remove(PromiseLoose, slot);
    }

    if (SSI@asyncPromise[slot][E_PROMISE_FIRST] != 0) {
        for (new next = SSI@asyncPromise[slot][E_PROMISE_FIRST]; next != 0; next = SSI@asyncWait[next - 1][E_PROMISE_WAIT_NEXT]) {
            SSI@asyncWait[next - 1][E_PROMISE_WAIT_OUTPUT_SIZE] = 0;
            SSI@asyncWaitFree[SSI@asyncWaitFreeCount++] = next - 1;
        }

        SSI@asyncPromise[slot][E_PROMISE_FIRST] = 0;
        SSI@asyncPromise[slot][E_PROMISE_LAST]  = 0;
    }

    if (SSI@asyncPromise[slot][E_PROMISE_ARRAY] != 0) {
        SSI@asyncArrayFree[SSI@asyncArrayFreeCount++] = SSI@asyncPromise[slot][E_PROMISE_ARRAY] - 1;
        SSI@asyncPromise[slot][E_PROMISE_ARRAY] = 0;
    }

    SSI@asyncPromise[slot][E_PROMISE_TICKET] = -SSI@asyncPromise[slot][E_PROMISE_TICKET];
    SSI@asyncPromise[slot][E_PROMISE_HELD]   = 0;
    SSI@asyncFree[SSI@asyncFreeCount++] = slot;

    if (SSI@asyncPromise[slot][E_PROMISE_LINKS] != 0) {
        SSI_AsyncLinksInternal(slot, false);
    }
}

static stock SSI_AsyncLooseInternal(PromiseSlot:slot) {
    SSI@asyncPromise[slot][E_PROMISE_LOOSE] = true;
    Collection_Add(PromiseLoose, slot);

    if (!SSI@asyncSweeping) {
        SSI@asyncSweeping = true;
        SetTimer("@SSI_AsyncSweep", 0, false);
    }
}

/**
 * A `Promise_All` still waiting holds the promises made once that are done as
 * kept ones. The last to let one go makes it loose, never made once again, as
 * it may be inside its own `Promise_SetResult`.
 */
static stock SSI_AsyncHoldInternal(PromiseSlot:slot, PromiseSlot:joined, link) {
    SSI@asyncLink[link][E_PROMISE_LINK_NEXT]   = SSI@asyncPromise[joined][E_PROMISE_LINKS];
    SSI@asyncLink[link][E_PROMISE_LINK_TARGET] = Promise:SSI@asyncPromise[slot][E_PROMISE_TICKET];
    SSI@asyncLink[link][E_PROMISE_LINK_HOLD]   = true;
    SSI@asyncPromise[joined][E_PROMISE_LINKS]  = link + 1;
    SSI@asyncPromise[slot][E_PROMISE_ONCE]     = false;
    SSI@asyncPromise[slot][E_PROMISE_HELD]     += 1;

    if (SSI@asyncPromise[slot][E_PROMISE_LOOSE]) {
        SSI@asyncPromise[slot][E_PROMISE_LOOSE] = false;
        Collection_Remove(PromiseLoose, slot);
    }
}

/**
 * Tells the joins waiting for a promise that it is done or deleted, and lets go
 * of the promises a `Promise_All` holds.
 */
static stock SSI_AsyncLinksInternal(PromiseSlot:slot, bool:done) {
    new const
        ticket = SSI@asyncPromise[slot][E_PROMISE_TICKET]
    ;

    new
        next = SSI@asyncPromise[slot][E_PROMISE_LINKS]
    ;

    SSI@asyncPromise[slot][E_PROMISE_LINKS] = 0;

    while (next != 0) {
        new const
            link = next - 1,
            Promise:target = SSI@asyncLink[link][E_PROMISE_LINK_TARGET],
            index = SSI@asyncLink[link][E_PROMISE_LINK_INDEX],
            PromiseSlot:other = SSI_AsyncSlotInternal(target)
        ;

        next = SSI@asyncLink[link][E_PROMISE_LINK_NEXT];

        if (other == INVALID_PROMISE_SLOT) {
            SSI@asyncLinkFree[SSI@asyncLinkFreeCount++] = link;

            continue;
        }

        if (SSI@asyncLink[link][E_PROMISE_LINK_HOLD]) {
            SSI@asyncLinkFree[SSI@asyncLinkFreeCount++] = link;

            if (SSI@asyncPromise[other][E_PROMISE_HELD] != 0 && --SSI@asyncPromise[other][E_PROMISE_HELD] == 0) {
                SSI_AsyncLooseInternal(other);
            }

            continue;
        }

        if (SSI@asyncPromise[other][E_PROMISE_DONE]) {
            SSI@asyncLinkFree[SSI@asyncLinkFreeCount++] = link;

            continue;
        }

        if (SSI@asyncPromise[other][E_PROMISE_ANY]) {
            SSI@asyncLinkFree[SSI@asyncLinkFreeCount++] = link;

            if (done) {
                Promise_SetResult(target, index);
            } else if (--SSI@asyncPromise[other][E_PROMISE_REMAINING] == 0) {
                SSI_AsyncFreeInternal(other);
            }

            continue;
        }

        if (!done) {
            SSI@asyncLinkFree[SSI@asyncLinkFreeCount++] = link;
            SSI_AsyncFreeInternal(other);
        } else if (--SSI@asyncPromise[other][E_PROMISE_REMAINING] == 0) {
            SSI@asyncLinkFree[SSI@asyncLinkFreeCount++] = link;
            Promise_SetResult(target, 0);
        } else if (SSI@asyncPromise[slot][E_PROMISE_TICKET] == ticket && (SSI@asyncPromise[slot][E_PROMISE_ONCE] || SSI@asyncPromise[slot][E_PROMISE_HELD] != 0)) {
            SSI_AsyncHoldInternal(slot, other, link);
        } else {
            SSI@asyncLinkFree[SSI@asyncLinkFreeCount++] = link;
        }
    }
}

static stock Promise:SSI_AsyncJoinInternal(bool:any, frame) {
    new const
        count = SSI@Amx_Read(frame + 8) / 4
    ;

    new
        pending,
        held
    ;

    for (new i; i != count; ++i) {
        new const
            Promise:promise = Promise:SSI@Amx_Read(SSI@Amx_Read(frame + 12 + i * 4)),
            PromiseSlot:input = SSI_AsyncSlotInternal(promise)
        ;

        if (input == INVALID_PROMISE_SLOT) {
            return Promise:SSI_AsyncFailInternal("Promise_All or Promise_Any of something that is not a promise", _:promise);
        }

        if (!SSI@asyncPromise[input][E_PROMISE_DONE]) {
            ++pending;
        } else if (any) {
            new const
                Promise:joined = Promise_New(true)
            ;

            Promise_SetResult(joined, i);

            return joined;
        } else if (SSI@asyncPromise[input][E_PROMISE_ONCE] || SSI@asyncPromise[input][E_PROMISE_HELD] != 0) {
            ++held;
        }
    }

    if (pending + held > SSI@asyncLinkFreeCount + SSI_ASYNC_LINKS - SSI@asyncLinkHigh) {
        return Promise:SSI_AsyncFailInternal("SSI_ASYNC_LINKS promises are joined already", SSI_ASYNC_LINKS);
    }

    new const
        Promise:joined = Promise_New(true)
    ;

    if (joined == INVALID_PROMISE) {
        return INVALID_PROMISE;
    }

    if (pending == 0) {
        Promise_SetResult(joined, any ? -1 : 0);

        return joined;
    }

    new const
        PromiseSlot:slot = PromiseSlot:(_:joined % _:MAX_PROMISES)
    ;

    SSI@asyncPromise[slot][E_PROMISE_ANY]       = any;
    SSI@asyncPromise[slot][E_PROMISE_REMAINING] = pending;

    for (new i; i != count; ++i) {
        new const
            PromiseSlot:input = PromiseSlot:(SSI@Amx_Read(SSI@Amx_Read(frame + 12 + i * 4)) % _:MAX_PROMISES),
            bool:done = SSI@asyncPromise[input][E_PROMISE_DONE]
        ;

        if (done && !SSI@asyncPromise[input][E_PROMISE_ONCE] && SSI@asyncPromise[input][E_PROMISE_HELD] == 0) {
            continue;
        }

        new const
            link = (SSI@asyncLinkFreeCount != 0) ? SSI@asyncLinkFree[--SSI@asyncLinkFreeCount] : SSI@asyncLinkHigh++
        ;

        if (done) {
            SSI_AsyncHoldInternal(input, slot, link);

            continue;
        }

        SSI@asyncLink[link][E_PROMISE_LINK_NEXT]   = SSI@asyncPromise[input][E_PROMISE_LINKS];
        SSI@asyncLink[link][E_PROMISE_LINK_TARGET] = joined;
        SSI@asyncLink[link][E_PROMISE_LINK_INDEX]  = i;
        SSI@asyncLink[link][E_PROMISE_LINK_HOLD]   = false;
        SSI@asyncPromise[input][E_PROMISE_LINKS]   = link + 1;
    }

    return joined;
}

/**
 * Writes the string or the array of a promise to an address, and gives the
 * length or the cells written. A promise with neither leaves it as it is.
 */
static stock SSI_AsyncFillInternal(PromiseSlot:slot, address, size) {
    new const
        block = SSI@asyncPromise[slot][E_PROMISE_ARRAY] - 1
    ;

    if (size <= 0 || block == -1) {
        return 0;
    }

    new const
        held = SSI@asyncPromise[slot][E_PROMISE_ARRAY_SIZE]
    ;

    if (SSI@asyncPromise[slot][E_PROMISE_STRING]) {
        new const
            length = min(size - 1, max(held - 1, 0))
        ;

        for (new i; i != length; ++i) {
            SSI@Amx_Write(address + i * 4, SSI@asyncArray[block][i]);
        }

        SSI@Amx_Write(address + length * 4, EOS);

        return length;
    }

    new const
        count = min(size, held)
    ;

    for (new i; i != count; ++i) {
        SSI@Amx_Write(address + i * 4, SSI@asyncArray[block][i]);
    }

    return count;
}

/**
 * Where the array of `await_arr` is for the function that waits: `1` in its
 * frame, `0` a global, `-1` elsewhere on the stack, as a frame that may be
 * gone.
 */
static stock SSI_AsyncWhereInternal(below, span) {
    if (below <= SSI@asyncOutput < below + span) {
        return 1;
    }

    if (SSI@asyncOutput >= __emit(lctrl 2)) {
        return -1;
    }

    return 0;
}

static stock SSI_AsyncKeepArrayInternal(PromiseSlot:slot) {
    new
        block
    ;

    if (SSI@asyncArrayFreeCount != 0) {
        block = SSI@asyncArrayFree[--SSI@asyncArrayFreeCount];
    } else if (SSI@asyncArrayHigh != SSI_ASYNC_ARRAYS) {
        block = SSI@asyncArrayHigh++;
    } else {
        return -1;
    }

    SSI@asyncPromise[slot][E_PROMISE_ARRAY] = block + 1;

    return block;
}

/**
 * Prints why and stops the callback with a run time error: an odd index is
 * always outside `none`, whatever the value. The array of an `await_arr`
 * refused is forgotten, or the next `await` of its promise would fill it.
 */
static stock SSI_AsyncFailInternal(const reason[], value) {
    new
        none[1]
    ;

    SSI@asyncOutputPromise = Promise:0;
    printf("[async] %s (%i)", reason, value);

    return none[value | 1];
}

/**
 * The operands of an opcode that changes PRI alone, `-1` for any other.
 */
static stock SSI_AsyncPriOpInternal(cell) {
    if (cell == SSI@amxOpcode[SSI_OP_ADD] || cell == SSI@amxOpcode[SSI_OP_SUB] || cell == SSI@amxOpcode[SSI_OP_SUB_ALT] || cell == SSI@amxOpcode[SSI_OP_SMUL] || cell == SSI@amxOpcode[SSI_OP_UMUL]) {
        return 0;
    }

    if (cell == SSI@amxOpcode[SSI_OP_AND] || cell == SSI@amxOpcode[SSI_OP_OR] || cell == SSI@amxOpcode[SSI_OP_XOR] || cell == SSI@amxOpcode[SSI_OP_SHL] || cell == SSI@amxOpcode[SSI_OP_SHR] || cell == SSI@amxOpcode[SSI_OP_SSHR]) {
        return 0;
    }

    if (cell == SSI@amxOpcode[SSI_OP_NOT] || cell == SSI@amxOpcode[SSI_OP_NEG] || cell == SSI@amxOpcode[SSI_OP_INVERT] || cell == SSI@amxOpcode[SSI_OP_ZERO_PRI] || cell == SSI@amxOpcode[SSI_OP_INC_PRI] || cell == SSI@amxOpcode[SSI_OP_DEC_PRI]) {
        return 0;
    }

    if (cell == SSI@amxOpcode[SSI_OP_EQ] || cell == SSI@amxOpcode[SSI_OP_NEQ] || cell == SSI@amxOpcode[SSI_OP_SLESS] || cell == SSI@amxOpcode[SSI_OP_SLEQ] || cell == SSI@amxOpcode[SSI_OP_SGRTR] || cell == SSI@amxOpcode[SSI_OP_SGEQ]) {
        return 0;
    }

    if (cell == SSI@amxOpcode[SSI_OP_ADD_C] || cell == SSI@amxOpcode[SSI_OP_SMUL_C] || cell == SSI@amxOpcode[SSI_OP_CONST_PRI] || cell == SSI@amxOpcode[SSI_OP_EQ_C_PRI] || cell == SSI@amxOpcode[SSI_OP_SHL_C_PRI] || cell == SSI@amxOpcode[SSI_OP_SHR_C_PRI]) {
        return 1;
    }

    return -1;
}

/**
 * The cell kept on the stack, counted from the last one pushed, that the code
 * after an await stores into, as `cells[i] = await F()` keeps the address of
 * `cells[i]`. `-1` when there is none.
 */
static stock SSI_AsyncStoreInternal(ret) {
    new
        address = ret,
        popped,
        pri = -1,
        alt = -1
    ;

    for (;;) {
        new const
            cell = SSI@Amx_Read(address + SSI@amxCode),
            operands = SSI_AsyncPriOpInternal(cell)
        ;

        if (cell == SSI@amxOpcode[SSI_OP_STOR_I] || cell == SSI@amxOpcode[SSI_OP_STRB_I]) {
            return alt;
        }

        if (operands != -1) {
            pri = -1;
            address += operands * 4;
        } else if (cell == SSI@amxOpcode[SSI_OP_POP_ALT]) {
            alt = popped++;
        } else if (cell == SSI@amxOpcode[SSI_OP_POP_PRI]) {
            pri = popped++;
        } else if (cell == SSI@amxOpcode[SSI_OP_MOVE_ALT]) {
            alt = pri;
        } else if (cell == SSI@amxOpcode[SSI_OP_MOVE_PRI]) {
            pri = alt;
        } else if (cell == SSI@amxOpcode[SSI_OP_XCHG]) {
            new const
                swapped = pri
            ;

            pri = alt;
            alt = swapped;
        } else {
            return -1;
        }

        address += 4;
    }
}

/**
 * The arguments of a call pushed before an await that is one of them, as
 * `Foo(await F(), text)` pushes `text` first. Not above `0` when the await
 * is no argument, or the last one.
 */
static stock SSI_AsyncPendingInternal(ret) {
    new
        address = ret,
        pushed
    ;

    for (;;) {
        new const
            cell = SSI@Amx_Read(address + SSI@amxCode)
        ;

        if (pushed == 0) {
            new const
                operands = SSI_AsyncPriOpInternal(cell)
            ;

            if (cell == SSI@amxOpcode[SSI_OP_PUSH_PRI]) {
                pushed = 1;
            } else if (operands != -1) {
                address += operands * 4;
            } else if (cell != SSI@amxOpcode[SSI_OP_POP_ALT] && cell != SSI@amxOpcode[SSI_OP_POP_PRI]) {
                return 0;
            }

            address += 4;

            continue;
        }

        if (cell == SSI@amxOpcode[SSI_OP_SYSREQ_N]) {
            return SSI@Amx_Read(address + 8 + SSI@amxCode) / 4 - pushed;
        }

        if (cell == SSI@amxOpcode[SSI_OP_PUSH_C]) {
            new const
                next = SSI@Amx_Read(address + 8 + SSI@amxCode)
            ;

            if (next == SSI@amxOpcode[SSI_OP_CALL] || next == SSI@amxOpcode[SSI_OP_SYSREQ_C]) {
                return SSI@Amx_Read(address + 4 + SSI@amxCode) / 4 - pushed;
            }
        } else if (cell != SSI@amxOpcode[SSI_OP_PUSH_S] && cell != SSI@amxOpcode[SSI_OP_PUSH_ADR] && cell != SSI@amxOpcode[SSI_OP_PUSH]) {
            return 0;
        }

        ++pushed;
        address += 8;
    }
}

static stock SSI_AsyncJumpInternal() {
    __emit(
        lctrl 5,
        load.alt SSI@asyncJumpLocals,
        sub,
        sctrl 4,
        push.c 0,
        push SSI@asyncJumpReturn,
        lctrl 5,
        push.pri,
        load.pri SSI@asyncJumpResult,
        retn
    );
}

static stock SSI_AsyncResumeInternal(wait, result) {
    new
        waitRow,
        locals,
        args,
        span,
        image,
        top
    ;

    __emit(
        load.s.pri wait,
        const.alt SSI@asyncWait,
        idxaddr,
        move.alt,
        load.i,
        add,
        stor.s.pri waitRow,
        add.c SSI_ASYNC_RETURN_AT,
        load.i,
        stor.pri SSI@asyncJumpReturn,
        load.s.pri waitRow,
        add.c SSI_ASYNC_LOCALS_AT,
        load.i,
        stor.s.pri locals,
        stor.pri SSI@asyncJumpLocals,
        load.s.pri waitRow,
        add.c SSI_ASYNC_ARGS_AT,
        load.i,
        stor.s.pri args,
        load.s.alt locals,
        add,
        add.c 12,
        stor.s.pri span,
        load.s.pri result,
        stor.pri SSI@asyncJumpResult,
        load.s.pri wait,
        const.alt SSI@asyncImage,
        idxaddr,
        move.alt,
        load.i,
        add,
        stor.s.pri image,
        lctrl 4,
        stor.s.pri top,
        load.s.pri waitRow,
        add.c SSI_ASYNC_ADDRESS_AT,
        load.i,
        eq.c.pri -1,
        jzer resume_move,
        load.s.pri waitRow,
        add.c SSI_ASYNC_OUTPUT_SIZE_AT,
        load.i,
        jnz resume_move
    );

resume_copy:
    __emit(
        load.pri SSI@asyncWaitFreeCount,
        const.alt SSI@asyncWaitFree,
        idxaddr,
        move.alt,
        load.s.pri wait,
        stor.i,
        inc SSI@asyncWaitFreeCount,
        load.s.pri span,
        sref.pri SSI@asyncPatchResume,
        load.s.pri top,
        load.s.alt span,
        sub,
        sctrl 4,
        move.alt,
        load.s.pri image,
        movs 4,
        load.s.pri top,
        load.s.alt args,
        sub,
        sctrl 4,
        push.s args,
        call SSI_AsyncJumpInternal,
        load.s.pri top,
        sctrl 4
    );

    return;

resume_move:
    if (SSI@asyncWait[wait][E_PROMISE_WAIT_ADDRESS] != -1) {
        new const
            stored = SSI@asyncWait[wait][E_PROMISE_WAIT_ADDRESS],
            below  = SSI@asyncWait[wait][E_PROMISE_WAIT_BELOW]
        ;

        if (below <= SSI@asyncImage[wait][stored] < below + span) {
            SSI@asyncImage[wait][stored] += top - span - below;
        }
    }

    if (SSI@asyncWait[wait][E_PROMISE_WAIT_OUTPUT_SIZE] != 0) {
        new const
            output = SSI@asyncWait[wait][E_PROMISE_WAIT_OUTPUT]
        ;

        SSI_AsyncFillInternal(SSI@asyncResumeSlot, SSI@asyncWait[wait][E_PROMISE_WAIT_IN_FRAME] ? image + output : output, SSI@asyncWait[wait][E_PROMISE_WAIT_OUTPUT_SIZE]);
        SSI@asyncWait[wait][E_PROMISE_WAIT_OUTPUT_SIZE] = 0;
    }

    __emit(jump resume_copy);
}

#if defined _streamer_included && defined STREAMER_ENABLE_TAGS
    /**
     * After the items of a streamer type were destroyed at once, deletes the
     * promises of the ones that are gone.
     */
    static stock SSI_AsyncFreeGoneInternal(type) {
        for (new group; group != SSI_ASYNC_OWNER_GROUPS; ++group) {
            new
                next
            ;

            for (new at = SSI@asyncOwnerHead[group]; at != 0; at = next) {
                new const
                    PromiseSlot:slot = PromiseSlot:(at - 1),
                    owner = SSI@asyncPromise[slot][E_PROMISE_OWNER],
                    tag = SSI@asyncPromise[slot][E_PROMISE_OWNER_TAG]
                ;

                new
                    bool:gone
                ;

                next = SSI@asyncPromise[slot][E_PROMISE_OWNER_NEXT];

                switch (type) {
                    case STREAMER_TYPE_OBJECT: {
                        gone = tag == tagof(STREAMER_TAG_OBJECT:) && !IsValidDynamicObject(STREAMER_TAG_OBJECT:owner);
                    }
                    case STREAMER_TYPE_PICKUP: {
                        gone = tag == tagof(STREAMER_TAG_PICKUP:) && !IsValidDynamicPickup(STREAMER_TAG_PICKUP:owner);
                    }
                    case STREAMER_TYPE_CP: {
                        gone = tag == tagof(STREAMER_TAG_CP:) && !IsValidDynamicCP(STREAMER_TAG_CP:owner);
                    }
                    case STREAMER_TYPE_RACE_CP: {
                        gone = tag == tagof(STREAMER_TAG_RACE_CP:) && !IsValidDynamicRaceCP(STREAMER_TAG_RACE_CP:owner);
                    }
                    case STREAMER_TYPE_MAP_ICON: {
                        gone = tag == tagof(STREAMER_TAG_MAP_ICON:) && !IsValidDynamicMapIcon(STREAMER_TAG_MAP_ICON:owner);
                    }
                    case STREAMER_TYPE_3D_TEXT_LABEL: {
                        gone = tag == tagof(STREAMER_TAG_3D_TEXT_LABEL:) && !IsValidDynamic3DTextLabel(STREAMER_TAG_3D_TEXT_LABEL:owner);
                    }
                    case STREAMER_TYPE_AREA: {
                        gone = tag == tagof(STREAMER_TAG_AREA:) && !IsValidDynamicArea(STREAMER_TAG_AREA:owner);
                    }
                    case STREAMER_TYPE_ACTOR: {
                        gone = tag == tagof(STREAMER_TAG_ACTOR:) && !IsValidDynamicActor(STREAMER_TAG_ACTOR:owner);
                    }
                    default: {}
                }

                if (gone && SSI@asyncPromise[slot][E_PROMISE_OWNED]) {
                    SSI_AsyncFreeInternal(slot);
                }
            }
        }
    }
#endif

/**
 * # External
 */

stock Promise:Promise_New(bool:once = false) {
    new
        PromiseSlot:slot,
        row,
        ticket
    ;

    __emit(
        load.pri SSI@asyncFreeCount,
        jzer promise_new_high,
        dec.pri,
        stor.pri SSI@asyncFreeCount,
        const.alt SSI@asyncFree,
        lidx,
        stor.s.pri slot,
        jump promise_new_slot
    );

promise_new_high:
    __emit(
        load.pri SSI@asyncPromiseHigh,
        const.alt SSI_ASYNC_PROMISES,
        jeq promise_new_full,
        inc SSI@asyncPromiseHigh,
        stor.s.pri slot
    );

promise_new_slot:
    __emit(
        load.s.pri slot,
        const.alt SSI@asyncPromise,
        idxaddr,
        move.alt,
        load.i,
        add,
        stor.s.pri row,
        load.i,
        neg,
        jzer promise_new_first,
        const.alt SSI_ASYNC_TICKET_LIMIT,
        jsgrtr promise_new_first,
        add.c SSI_ASYNC_PROMISES,
        stor.s.pri ticket,
        jump promise_new_ticket
    );

promise_new_first:
    __emit(
        load.s.pri slot,
        add.c SSI_ASYNC_PROMISES,
        stor.s.pri ticket
    );

promise_new_ticket:
    __emit(
        load.s.pri ticket,
        load.s.alt row,
        stor.i,
        load.s.pri row,
        add.c SSI_ASYNC_DONE_AT,
        move.alt,
        zero.pri,
        stor.i,
        load.s.pri row,
        add.c SSI_ASYNC_ONCE_AT,
        move.alt,
        load.s.pri once,
        stor.i
    );

    return Promise:ticket;

promise_new_full:
    return INVALID_PROMISE;
}

stock bool:Promise_SetResult(Promise:promise, {_, bool, Float}:result) {
    new
        PromiseSlot:slot,
        row,
        wait,
        resumed
    ;

    __emit(
        load.s.pri promise,
        const.alt SSI_ASYNC_PROMISES,
        jsless set_result_none,
        load.s.alt promise,
        const.pri SSI_ASYNC_PROMISES,
        sdiv.alt,
        move.pri,
        stor.s.pri slot,
        const.alt SSI@asyncPromise,
        idxaddr,
        move.alt,
        load.i,
        add,
        stor.s.pri row,
        load.i,
        load.s.alt promise,
        jneq set_result_none,
        load.s.pri row,
        add.c SSI_ASYNC_DONE_AT,
        load.i,
        jnz set_result_none,
        load.s.pri row,
        add.c SSI_ASYNC_RESULT_AT,
        move.alt,
        load.s.pri result,
        stor.i,
        load.s.pri row,
        add.c SSI_ASYNC_DONE_AT,
        move.alt,
        const.pri 1,
        stor.i,
        load.s.pri row,
        add.c SSI_ASYNC_LINKS_AT,
        load.i,
        jnz set_result_links
    );

set_result_next:
    __emit(
        load.s.pri row,
        add.c SSI_ASYNC_FIRST_AT,
        load.i,
        jzer set_result_done,
        add.c -1,
        stor.s.pri wait,
        const.alt SSI@asyncWait,
        idxaddr,
        move.alt,
        load.i,
        add,
        load.i,
        push.pri,
        load.s.pri row,
        add.c SSI_ASYNC_FIRST_AT,
        move.alt,
        pop.pri,
        stor.i,
        load.s.pri slot,
        stor.pri SSI@asyncResumeSlot,
        push.s result,
        push.s wait,
        push.c 8,
        call SSI_AsyncResumeInternal,
        inc.s resumed,
        load.s.pri row,
        load.i,
        load.s.alt promise,
        jeq set_result_next
    );

    return true;

set_result_done:
    __emit(
        load.s.pri row,
        add.c SSI_ASYNC_LAST_AT,
        move.alt,
        zero.pri,
        stor.i,
        load.s.pri row,
        add.c SSI_ASYNC_ONCE_AT,
        load.i,
        jzer set_result_kept,
        load.s.pri resumed,
        jzer set_result_loose,
        load.s.pri row,
        add.c SSI_ASYNC_OWNED_AT,
        load.i,
        jnz set_result_full,
        load.s.pri row,
        add.c SSI_ASYNC_ARRAY_AT,
        load.i,
        jnz set_result_full,
        load.s.pri row,
        load.i,
        neg,
        load.s.alt row,
        stor.i,
        load.pri SSI@asyncFreeCount,
        const.alt SSI@asyncFree,
        idxaddr,
        move.alt,
        load.s.pri slot,
        stor.i,
        inc SSI@asyncFreeCount
    );

set_result_kept:
    return true;

set_result_loose:
    SSI_AsyncLooseInternal(slot);

    return true;

set_result_full:
    SSI_AsyncFreeInternal(slot);

    return true;

set_result_links:
    SSI_AsyncLinksInternal(slot, true);

    if (SSI@asyncPromise[slot][E_PROMISE_TICKET] != _:promise) {
        return true;
    }

    __emit(jump set_result_next);

set_result_none:
    return false;
}

stock Promise_Await(Promise:promise) {
    new
        PromiseSlot:slot,
        row,
        ret,
        outer,
        below,
        args,
        locals,
        span,
        site,
        wait,
        waitRow,
        yielded
    ;

    __emit(
        load.s.pri promise,
        const.alt SSI_ASYNC_PROMISES,
        jsless await_invalid,
        load.s.alt promise,
        const.pri SSI_ASYNC_PROMISES,
        sdiv.alt,
        move.pri,
        stor.s.pri slot,
        const.alt SSI@asyncPromise,
        idxaddr,
        move.alt,
        load.i,
        add,
        stor.s.pri row,
        load.i,
        load.s.alt promise,
        jneq await_invalid,
        load.s.pri row,
        add.c SSI_ASYNC_DONE_AT,
        load.i,
        jzer await_wait,
        zero.pri,
        stor.pri SSI@asyncYield,
        load.pri SSI@asyncOutputPromise,
        jnz await_output
    );

await_taken:
    __emit(
        load.s.pri row,
        add.c SSI_ASYNC_ONCE_AT,
        load.i,
        jzer await_done,
        push.s slot,
        push.c 4,
        call SSI_AsyncFreeInternal
    );

await_done:
    return __emit(
        load.s.pri row,
        add.c SSI_ASYNC_RESULT_AT,
        load.i
    );

await_wait:
    __emit(
        load.pri SSI@asyncPatchSave,
        jzer await_init
    );

await_ready:
    __emit(
        load.s.pri 4,
        stor.s.pri ret,
        load.s.pri 0,
        stor.s.pri outer,
        lctrl 5,
        move.alt,
        load.s.pri 8,
        add,
        add.c 12,
        stor.s.pri below,
        load.s.pri outer,
        add.c 8,
        load.i,
        stor.s.pri args,
        zero.alt,
        jsgeq await_args,
        load.s.pri outer,
        load.i,
        add.c 8,
        load.i,
        stor.s.pri args
    );

await_args:
    __emit(
        load.s.pri outer,
        load.s.alt below,
        sub,
        stor.s.pri locals,
        load.s.alt args,
        add,
        add.c 12,
        stor.s.pri span,
        const.alt SSI_ASYNC_SPAN_MAX,
        jsgrtr await_large,
        load.s.pri ret,
        shr.c.pri 2,
        const.alt SSI_ASYNC_SITE_MASK,
        and,
        const.alt SSI@asyncSite,
        idxaddr,
        move.alt,
        load.i,
        add,
        stor.s.pri site,
        load.i,
        load.s.alt ret,
        jneq await_site
    );

await_known:
    __emit(
        load.pri SSI@asyncWaitFreeCount,
        jzer await_high,
        dec.pri,
        stor.pri SSI@asyncWaitFreeCount,
        const.alt SSI@asyncWaitFree,
        lidx,
        stor.s.pri wait,
        jump await_slot
    );

await_high:
    __emit(
        load.pri SSI@asyncWaitHigh,
        const.alt SSI_ASYNC_WAITS,
        jeq await_full,
        inc SSI@asyncWaitHigh,
        stor.s.pri wait
    );

await_slot:
    __emit(
        load.s.pri wait,
        const.alt SSI@asyncWait,
        idxaddr,
        move.alt,
        load.i,
        add,
        stor.s.pri waitRow,
        move.alt,
        zero.pri,
        stor.i,
        load.s.pri waitRow,
        add.c SSI_ASYNC_RETURN_AT,
        move.alt,
        load.s.pri ret,
        stor.i,
        load.s.pri waitRow,
        add.c SSI_ASYNC_LOCALS_AT,
        move.alt,
        load.s.pri locals,
        stor.i,
        load.s.pri waitRow,
        add.c SSI_ASYNC_ARGS_AT,
        move.alt,
        load.s.pri args,
        stor.i,
        load.s.pri site,
        add.c SSI_ASYNC_SITE_ADDRESS_AT,
        load.i,
        push.pri,
        load.s.pri waitRow,
        add.c SSI_ASYNC_ADDRESS_AT,
        move.alt,
        pop.pri,
        stor.i,
        eq.c.pri -1,
        jnz await_link,
        load.s.pri waitRow,
        add.c SSI_ASYNC_BELOW_AT,
        move.alt,
        load.s.pri below,
        stor.i
    );

await_link:
    __emit(
        load.pri SSI@asyncOutputPromise,
        jnz await_pending
    );

await_linking:
    __emit(
        load.s.pri row,
        add.c SSI_ASYNC_LAST_AT,
        load.i,
        jzer await_first,
        add.c -1,
        const.alt SSI@asyncWait,
        idxaddr,
        move.alt,
        load.i,
        add,
        move.alt,
        load.s.pri wait,
        inc.pri,
        stor.i,
        jump await_last
    );

await_first:
    __emit(
        load.s.pri row,
        add.c SSI_ASYNC_FIRST_AT,
        move.alt,
        load.s.pri wait,
        inc.pri,
        stor.i
    );

await_last:
    __emit(
        load.s.pri row,
        add.c SSI_ASYNC_LAST_AT,
        move.alt,
        load.s.pri wait,
        inc.pri,
        stor.i,
        load.pri SSI@asyncYield,
        stor.s.pri yielded,
        zero.pri,
        stor.pri SSI@asyncYield,
        load.s.pri wait,
        const.alt SSI@asyncImage,
        idxaddr,
        move.alt,
        load.i,
        add,
        move.alt,
        load.s.pri span,
        sref.pri SSI@asyncPatchSave,
        load.s.pri below,
        movs 4,
        load.s.pri locals,
        jzer await_return,
        load.s.pri outer,
        add.c -4,
        load.i,
        const.alt SSI_ASYNC_FRESH_CELL,
        jneq await_return,
        push.c 1,
        push.c 4,
        call Promise_New,
        stor.s.pri yielded,
        load.s.pri wait,
        const.alt SSI@asyncImage,
        idxaddr,
        move.alt,
        load.i,
        add,
        load.s.alt locals,
        add,
        add.c -4,
        move.alt,
        load.s.pri yielded,
        stor.i
    );

await_return:
    __emit(
        load.s.alt yielded,
        load.s.pri outer,
        sctrl 4,
        move.pri,
        retn
    );

await_invalid:
    return SSI_AsyncFailInternal("await on something that is not a promise", _:promise);

await_output:
    if (SSI@asyncOutputPromise == promise) {
        outer = __emit(load.s.pri 0);
        below = __emit(lctrl 5) + 16;
        args  = SSI@Amx_Read(outer + 8);

        if (args < 0) {
            args = SSI@Amx_Read(SSI@Amx_Read(outer) + 8);
        }

        if (SSI_AsyncWhereInternal(below, outer - below + args + 12) == -1) {
            SSI@asyncOutputPromise = Promise:0;

            return SSI_AsyncFailInternal("the array of await_arr or await_str is not of the function that waits", SSI@asyncOutput);
        }

        SSI_AsyncFillInternal(slot, SSI@asyncOutput, SSI@asyncOutputSize);
    }

    SSI@asyncOutputPromise = Promise:0;
    __emit(jump await_taken);

await_pending:
    if (SSI@asyncOutputPromise == promise) {
        new const
            where = SSI_AsyncWhereInternal(below, span)
        ;

        if (where == -1) {
            SSI@asyncOutputPromise = Promise:0;
            SSI@asyncWaitFree[SSI@asyncWaitFreeCount++] = wait;

            return SSI_AsyncFailInternal("the array of await_arr or await_str is not of the function that waits", SSI@asyncOutput);
        }

        SSI@asyncWait[wait][E_PROMISE_WAIT_OUTPUT]      = (where == 1) ? SSI@asyncOutput - below : SSI@asyncOutput;
        SSI@asyncWait[wait][E_PROMISE_WAIT_IN_FRAME]    = (where == 1);
        SSI@asyncWait[wait][E_PROMISE_WAIT_OUTPUT_SIZE] = SSI@asyncOutputSize;
    }

    SSI@asyncOutputPromise = Promise:0;
    __emit(jump await_linking);

await_init:
    SSI@Amx_Ready();
    SSI@asyncPatchSave = SSI@Amx_Operand(__addressof(Promise_Await), SSI_OP_MOVS);
    SSI@asyncPatchResume = SSI@Amx_Operand(__addressof(SSI_AsyncResumeInternal), SSI_OP_MOVS);

    if (SSI@asyncPatchSave == 0 || SSI@asyncPatchResume == 0) {
        SSI@asyncPatchSave = 0;

        return SSI_AsyncFailInternal("the code of Promise_Await is not as SSI\\async expects", 0);
    }

    __emit(jump await_ready);

await_large:
    return SSI_AsyncFailInternal("the function waiting has more cells than SSI_ASYNC_CELLS", span / 4);

await_site:
    if (SSI@Amx_Read(ret + SSI@amxCode) == SSI@amxOpcode[SSI_OP_HEAP]) {
        return SSI_AsyncFailInternal("await is an argument of a function with ...", ret);
    }

    if (SSI_AsyncPendingInternal(ret) > 0) {
        return SSI_AsyncFailInternal("await is an argument with others after it", ret);
    }

    SSI@asyncSite[(ret >>> 2) & (SSI_ASYNC_SITES - 1)][E_PROMISE_SITE_RETURN]  = ret;
    SSI@asyncSite[(ret >>> 2) & (SSI_ASYNC_SITES - 1)][E_PROMISE_SITE_ADDRESS] = SSI_AsyncStoreInternal(ret);

    __emit(jump await_known);

await_full:
    return SSI_AsyncFailInternal("MAX_PROMISE_WAITS functions are waiting already", MAX_PROMISE_WAITS);
}

stock bool:Promise_SetResultArray(Promise:promise, const {_, bool, Float}:result[], size = sizeof (result)) {
    new const
        PromiseSlot:slot = SSI_AsyncSlotInternal(promise)
    ;

    if (slot == INVALID_PROMISE_SLOT) {
        return false;
    }

    if (SSI@asyncPromise[slot][E_PROMISE_DONE]) {
        return false;
    }

    if (!(0 <= size <= SSI_ASYNC_ARRAY_CELLS)) {
        return false;
    }

    new const
        block = SSI_AsyncKeepArrayInternal(slot)
    ;

    if (block == -1) {
        return false;
    }

    SSI@asyncArray[block][0] = 0;
    memcpy(SSI@asyncArray[block], result, 0, size * 4, SSI_ASYNC_ARRAY_CELLS);
    SSI@asyncPromise[slot][E_PROMISE_ARRAY_SIZE] = size;
    SSI@asyncPromise[slot][E_PROMISE_STRING]     = false;

    return Promise_SetResult(promise, SSI@asyncArray[block][0]);
}

stock bool:Promise_SetResultString(Promise:promise, const result[]) {
    new const
        PromiseSlot:slot = SSI_AsyncSlotInternal(promise),
        length = strlen(result)
    ;

    if (slot == INVALID_PROMISE_SLOT) {
        return false;
    }

    if (SSI@asyncPromise[slot][E_PROMISE_DONE]) {
        return false;
    }

    if (length >= SSI_ASYNC_ARRAY_CELLS) {
        return false;
    }

    new const
        block = SSI_AsyncKeepArrayInternal(slot)
    ;

    if (block == -1) {
        return false;
    }

    SSI@asyncArray[block][0] = EOS;
    strcat(SSI@asyncArray[block], result, SSI_ASYNC_ARRAY_CELLS);
    SSI@asyncPromise[slot][E_PROMISE_ARRAY_SIZE] = length + 1;
    SSI@asyncPromise[slot][E_PROMISE_STRING]     = true;

    return Promise_SetResult(promise, SSI@asyncArray[block][0]);
}

stock Promise_GetResultArray(Promise:promise, {_, bool, Float}:output[], size = sizeof (output)) {
    new const
        PromiseSlot:slot = SSI_AsyncSlotInternal(promise)
    ;

    if (slot == INVALID_PROMISE_SLOT) {
        return 0;
    }

    if (!SSI@asyncPromise[slot][E_PROMISE_DONE] || SSI@asyncPromise[slot][E_PROMISE_ARRAY] == 0) {
        return 0;
    }

    new const
        address = __emit(load.s.pri output)
    ;

    return SSI_AsyncFillInternal(slot, address, size);
}

stock Promise_GetResultString(Promise:promise, output[], size = sizeof (output)) {
    return Promise_GetResultArray(promise, output, size);
}

stock Promise_Yield({_, bool, Float}:value) {
    SSI@asyncYield = value;
}

stock Promise:SSI@Async_Output(Promise:promise, {_, bool, Float}:output[], size) {
    if (SSI_AsyncSlotInternal(promise) != INVALID_PROMISE_SLOT) {
        SSI@asyncOutputPromise = promise;
        SSI@asyncOutput        = __emit(load.s.pri output);
        SSI@asyncOutputSize    = size;
    }

    return promise;
}

stock Promise:SSI@Async_Return(Promise:self, value) {
    new const
        Promise:promise = (self == SSI_ASYNC_FRESH) ? Promise_New(true) : self
    ;

    Promise_SetResult(promise, value);

    return promise;
}

stock Promise:SSI@Async_ReturnString(Promise:self, const value[]) {
    new const
        Promise:promise = (self == SSI_ASYNC_FRESH) ? Promise_New(true) : self
    ;

    if (!Promise_SetResultString(promise, value)) {
        Promise_SetResult(promise, 0);
    }

    return promise;
}

stock Promise:SSI@Async_ReturnArray(Promise:self, const {_, bool, Float}:value[], size = sizeof (value)) {
    new const
        Promise:promise = (self == SSI_ASYNC_FRESH) ? Promise_New(true) : self
    ;

    if (!Promise_SetResultArray(promise, value, size)) {
        Promise_SetResult(promise, 0);
    }

    return promise;
}

stock SSI@Async_End(Promise:self) {
    new const
        Promise:promise = SSI@Async_Return(self, 0),
        outer           = __emit(load.s.pri 0)
    ;

    __emit(
        load.s.alt promise,
        load.s.pri outer,
        sctrl 4,
        move.pri,
        retn
    );

    return 0;
}

stock bool:Promise_Keep(Promise:promise) {
    new const
        PromiseSlot:slot = SSI_AsyncSlotInternal(promise)
    ;

    if (slot == INVALID_PROMISE_SLOT) {
        return false;
    }

    SSI@asyncPromise[slot][E_PROMISE_ONCE] = false;
    SSI@asyncPromise[slot][E_PROMISE_HELD] = 0;

    if (SSI@asyncPromise[slot][E_PROMISE_LOOSE]) {
        SSI@asyncPromise[slot][E_PROMISE_LOOSE] = false;
        Collection_Remove(PromiseLoose, slot);
    }

    return true;
}

stock Promise:SSI@Async_Own(owner, tag, Promise:promise) {
    new const
        PromiseSlot:slot = SSI_AsyncSlotInternal(promise)
    ;

    if (slot == INVALID_PROMISE_SLOT) {
        return promise;
    }

    if (SSI@asyncPromise[slot][E_PROMISE_OWNED]) {
        SSI_AsyncUnownInternal(slot);
    }

    new const
        group = (owner ^ tag) & (SSI_ASYNC_OWNER_GROUPS - 1),
        head  = SSI@asyncOwnerHead[group]
    ;

    SSI@asyncPromise[slot][E_PROMISE_OWNED]      = true;
    SSI@asyncPromise[slot][E_PROMISE_OWNER]      = owner;
    SSI@asyncPromise[slot][E_PROMISE_OWNER_TAG]  = tag;
    SSI@asyncPromise[slot][E_PROMISE_OWNER_PREV] = 0;
    SSI@asyncPromise[slot][E_PROMISE_OWNER_NEXT] = head;

    if (head != 0) {
        SSI@asyncPromise[PromiseSlot:(head - 1)][E_PROMISE_OWNER_PREV] = _:slot + 1;
    }

    SSI@asyncOwnerHead[group] = _:slot + 1;

    return promise;
}

stock SSI@Async_FreeOwned(owner, tag) {
    new const
        group = (owner ^ tag) & (SSI_ASYNC_OWNER_GROUPS - 1)
    ;

    new
        freed,
        next
    ;

    for (new at = SSI@asyncOwnerHead[group]; at != 0; at = next) {
        new const
            PromiseSlot:slot = PromiseSlot:(at - 1)
        ;

        next = SSI@asyncPromise[slot][E_PROMISE_OWNER_NEXT];

        if (SSI@asyncPromise[slot][E_PROMISE_OWNER] != owner) {
            continue;
        }

        if (SSI@asyncPromise[slot][E_PROMISE_OWNER_TAG] != tag) {
            continue;
        }

        ++freed;

        if (SSI@asyncPromise[slot][E_PROMISE_OWNED]) {
            SSI_AsyncFreeInternal(slot);
        }
    }

    return freed;
}

stock Promise:Promise_Ms(interval) {
    new const
        Promise:promise = Promise_New(true)
    ;

    if (promise == INVALID_PROMISE) {
        return INVALID_PROMISE;
    }

    SetTimerEx("@SSI_AsyncTimer", interval, false, "i", _:promise);

    return promise;
}

stock Promise:Promise_All(Promise:...) {
    return SSI_AsyncJoinInternal(false, __emit(lctrl 5));
}

stock Promise:Promise_Any(Promise:...) {
    return SSI_AsyncJoinInternal(true, __emit(lctrl 5));
}

stock bool:Promise_IsValid(Promise:promise) {
    return SSI_AsyncSlotInternal(promise) != INVALID_PROMISE_SLOT;
}

stock bool:Promise_IsDone(Promise:promise) {
    new const
        PromiseSlot:slot = SSI_AsyncSlotInternal(promise)
    ;

    if (slot == INVALID_PROMISE_SLOT) {
        return false;
    }

    return SSI@asyncPromise[slot][E_PROMISE_DONE];
}

stock Promise_Result(Promise:promise) {
    new const
        PromiseSlot:slot = SSI_AsyncSlotInternal(promise)
    ;

    if (slot == INVALID_PROMISE_SLOT) {
        return 0;
    }

    if (!SSI@asyncPromise[slot][E_PROMISE_DONE]) {
        return 0;
    }

    return SSI@asyncPromise[slot][E_PROMISE_RESULT];
}

stock bool:Promise_Delete(Promise:promise) {
    new const
        PromiseSlot:slot = SSI_AsyncSlotInternal(promise)
    ;

    if (slot == INVALID_PROMISE_SLOT) {
        return false;
    }

    SSI_AsyncFreeInternal(slot);

    return true;
}

stock Promise_Count() {
    return SSI@asyncPromiseHigh - SSI@asyncFreeCount;
}

stock Promise_Waiting() {
    return SSI@asyncWaitHigh - SSI@asyncWaitFreeCount;
}

/**
 * # Calls
 */

public @SSI_AsyncTimer(Promise:promise) {
    Promise_SetResult(promise, 0);

    return 1;
}

public @SSI_AsyncSweep() {
    SSI@asyncSweeping = false;

    while (Collection_Count(PromiseLoose) != 0) {
        new
            PromiseSlot:slot = INVALID_PROMISE_SLOT
        ;

        foreach (new PromiseSlot:loose : PromiseLoose) {
            slot = loose;
            break;
        }

        SSI_AsyncFreeInternal(slot);
    }

    return 1;
}

hook OnPlayerConnect@Async(playerid) {
    Promise_FreeOwned(playerid);

    return 1;
}

hook OnPlayerDisconnect@Async(playerid, reason) {
    Promise_FreeOwned(playerid);

    return 1;
}

hook native bool:DestroyVehicle@Async(vehicleid) {
    Promise_FreeOwned(Vehicle:vehicleid);

    return DestroyVehicle(vehicleid);
}

hook native bool:DestroyObject@Async(objectid) {
    Promise_FreeOwned(Object:objectid);

    return DestroyObject(objectid);
}

hook native bool:DestroyPickup@Async(pickup) {
    Promise_FreeOwned(Pickup:pickup);

    return DestroyPickup(pickup);
}

#if defined _streamer_included && defined STREAMER_ENABLE_TAGS
    hook native DestroyDynamicObject@Async(STREAMER_TAG_OBJECT:objectid) {
        Promise_FreeOwned(objectid);

        return DestroyDynamicObject(objectid);
    }

    hook native DestroyDynamicPickup@Async(STREAMER_TAG_PICKUP:pickupid) {
        Promise_FreeOwned(pickupid);

        return DestroyDynamicPickup(pickupid);
    }

    hook native DestroyDynamicCP@Async(STREAMER_TAG_CP:checkpointid) {
        Promise_FreeOwned(checkpointid);

        return DestroyDynamicCP(checkpointid);
    }

    hook native DestroyDynamicRaceCP@Async(STREAMER_TAG_RACE_CP:checkpointid) {
        Promise_FreeOwned(checkpointid);

        return DestroyDynamicRaceCP(checkpointid);
    }

    hook native DestroyDynamicMapIcon@Async(STREAMER_TAG_MAP_ICON:iconid) {
        Promise_FreeOwned(iconid);

        return DestroyDynamicMapIcon(iconid);
    }

    hook native DestroyDynamic3DTextLabel@Async(STREAMER_TAG_3D_TEXT_LABEL:id) {
        Promise_FreeOwned(id);

        return DestroyDynamic3DTextLabel(id);
    }

    hook native DestroyDynamicArea@Async(STREAMER_TAG_AREA:areaid) {
        Promise_FreeOwned(areaid);

        return DestroyDynamicArea(areaid);
    }

    hook native DestroyDynamicActor@Async(STREAMER_TAG_ACTOR:actorid) {
        Promise_FreeOwned(actorid);

        return DestroyDynamicActor(actorid);
    }

    hook native DestroyAllDynamicObjects@Async() {
        new const
            result = DestroyAllDynamicObjects()
        ;

        SSI_AsyncFreeGoneInternal(STREAMER_TYPE_OBJECT);

        return result;
    }

    hook native DestroyAllDynamicPickups@Async() {
        new const
            result = DestroyAllDynamicPickups()
        ;

        SSI_AsyncFreeGoneInternal(STREAMER_TYPE_PICKUP);

        return result;
    }

    hook native DestroyAllDynamicCPs@Async() {
        new const
            result = DestroyAllDynamicCPs()
        ;

        SSI_AsyncFreeGoneInternal(STREAMER_TYPE_CP);

        return result;
    }

    hook native DestroyAllDynamicRaceCPs@Async() {
        new const
            result = DestroyAllDynamicRaceCPs()
        ;

        SSI_AsyncFreeGoneInternal(STREAMER_TYPE_RACE_CP);

        return result;
    }

    hook native DestroyAllDynamicMapIcons@Async() {
        new const
            result = DestroyAllDynamicMapIcons()
        ;

        SSI_AsyncFreeGoneInternal(STREAMER_TYPE_MAP_ICON);

        return result;
    }

    hook native DestroyAllDynamic3DTextLabels@Async() {
        new const
            result = DestroyAllDynamic3DTextLabels()
        ;

        SSI_AsyncFreeGoneInternal(STREAMER_TYPE_3D_TEXT_LABEL);

        return result;
    }

    hook native DestroyAllDynamicAreas@Async() {
        new const
            result = DestroyAllDynamicAreas()
        ;

        SSI_AsyncFreeGoneInternal(STREAMER_TYPE_AREA);

        return result;
    }

    hook native Streamer_DestroyAllItems@Async(type, serverwide = 1) {
        new const
            result = Streamer_DestroyAllItems(type, serverwide)
        ;

        SSI_AsyncFreeGoneInternal(type);

        return result;
    }
#endif
