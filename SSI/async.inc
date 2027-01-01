#if defined _INC_SSI_ASYNC
    #endinput
#endif
#define _INC_SSI_ASYNC

#include <SSI\server>
#include <SSI\amx>
#include <SSI\collection>
#include <SSI\hooks>

/**
 * Async tasks, the tasks of PawnPlus without a plugin: values that arrive
 * later, and functions that wait for them in the middle of their code:
 *
 *     BuyHouse(playerid, price) {
 *         new const
 *             response = await Dialog_ShowMessageBoxAsync(playerid, "House", "Buy it for $%i?", "Buy", "Leave", price)
 *         ;
 *
 *         if (!response) {
 *             return;
 *         }
 *
 *         new const
 *             error = await<playerid> MySQL_ThreadedQueryAsync(gDatabase, "INSERT INTO ... %i", price)
 *         ;
 *
 *         if (error != 0) {
 *             return;
 *         }
 *
 *         GivePlayerMoney(playerid, -price);
 *     }
 *
 * - `await` gives the result of an async task. While the async task has none,
 *   the function is saved with its arguments and locals and returns, so its
 *   caller and the server go on. When the result comes, it goes on from the
 *   `await`.
 * - The `async-*` libraries of `SSI_Extra` give async tasks for what answers
 *   once, as a dialog or a query. `AsyncTask_New` makes one that your code
 *   finishes with `AsyncTask_SetResult`. Time is for `SSI_Extra\inline-timers`.
 * - A function declared `async` is waited for too. It gives its caller an async
 *   task, and `return async` gives that async task its result:
 *
 *         async AsyncTask:LoadMoney(accountid) {
 *             new const
 *                 error = await MySQL_ThreadedQueryAsync(gDatabase, "SELECT ... %i", accountid)
 *             ;
 *
 *             if (error != 0) {
 *                 return async 0;
 *             }
 *
 *             return async GetMoneyFromCache();
 *         }
 *
 *         GivePlayerMoney(playerid, await LoadMoney(gAccountID[playerid]));
 *
 * - Any other function returns `0` to its caller when it waits, or the value
 *   given to `AsyncTask_Yield` before the `await`.
 * - `await<owner>` gives the async task an owner, as `EBC` gives one to an
 *   inline: when the player leaves or the vehicle is destroyed, the function
 *   never goes on. The owner is written without spaces, and `AsyncTask_Own`
 *   gives one to an async task waited for later.
 * - `await_str(name)` and `await_arr(cells)` fill a local or a global with the
 *   string or the array of an async task, which gets it from
 *   `AsyncTask_SetResultString`, `AsyncTask_SetResultArray`,
 *   `return async_string` or `return async_array`:
 *
 *         new
 *             name[MAX_PLAYER_NAME + 1]
 *         ;
 *
 *         await_str(name) FetchCharacterName(characterid);
 *
 * - `AsyncTask_All` waits for several async tasks at the same time, and
 *   `AsyncTask_Any` for the first of them:
 *
 *         await AsyncTask_All(LoadHouses(), LoadVehicles(), LoadBusinesses());
 *
 * - An async task made once, as those of `async` functions, is deleted when its
 *   result is taken, or at the end of the server tick when nobody takes it.
 *   `AsyncTask_Keep` keeps one.
 * - `SSI_Extra\async-pawnplus` makes async tasks of the tasks of PawnPlus, in a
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
 * - `await` takes a call, and `AsyncTask_Await` an async task in a variable. A
 *   string with a quote or a bracket and no pair, as `"it's"`, does not compile
 *   in the call of an `await`: put it in a variable first, or the call in
 *   `AsyncTask_Await`.
 * - A function holds at most `SSI_ASYNC_CELLS` cells of arguments and locals
 *   while it waits.
 */

/**
 * # Header
 */

#if !defined MAX_ASYNC_TASKS
    #define MAX_ASYNC_TASKS (AsyncTaskSlot:1024)
#endif

#if !defined MAX_ASYNC_TASK_WAITS
    #define MAX_ASYNC_TASK_WAITS (256)
#endif

#if !defined SSI_ASYNC_OWNER_GROUPS
    #define SSI_ASYNC_OWNER_GROUPS (64)
#endif

#if !defined SSI_ASYNC_CELLS
    #define SSI_ASYNC_CELLS (256)
#endif

#if !defined SSI_ASYNC_SITES
    #define SSI_ASYNC_SITES (256)
#endif

#if !defined SSI_ASYNC_ARRAYS
    #define SSI_ASYNC_ARRAYS (32)
#endif

#if !defined SSI_ASYNC_ARRAY_CELLS
    #define SSI_ASYNC_ARRAY_CELLS (256)
#endif

#if !defined SSI_ASYNC_LINKS
    #define SSI_ASYNC_LINKS (256)
#endif

#define INVALID_ASYNC_TASK (AsyncTask:-1)
#define INVALID_ASYNC_TASK_SLOT (AsyncTaskSlot:-1)

#define SSI_ASYNC_FRESH (AsyncTask:-0x5A5C17A5)

static enum E_ASYNC_TASK_DATA {
    E_ASYNC_TASK_TICKET,
    E_ASYNC_TASK_RESULT,
    bool:E_ASYNC_TASK_DONE,
    bool:E_ASYNC_TASK_ONCE,
    bool:E_ASYNC_TASK_LOOSE,
    bool:E_ASYNC_TASK_OWNED,
    E_ASYNC_TASK_FIRST,
    E_ASYNC_TASK_LAST,
    E_ASYNC_TASK_OWNER,
    E_ASYNC_TASK_OWNER_TAG,
    E_ASYNC_TASK_OWNER_PREV,
    E_ASYNC_TASK_OWNER_NEXT,
    E_ASYNC_TASK_ARRAY,
    E_ASYNC_TASK_ARRAY_SIZE,
    bool:E_ASYNC_TASK_STRING,
    E_ASYNC_TASK_LINKS,
    E_ASYNC_TASK_REMAINING,
    E_ASYNC_TASK_HELD,
    bool:E_ASYNC_TASK_ANY
};

static enum E_ASYNC_TASK_WAIT_DATA {
    E_ASYNC_TASK_WAIT_NEXT,
    E_ASYNC_TASK_WAIT_RETURN,
    E_ASYNC_TASK_WAIT_LOCALS,
    E_ASYNC_TASK_WAIT_ARGS,
    E_ASYNC_TASK_WAIT_BELOW,
    E_ASYNC_TASK_WAIT_ADDRESS,
    E_ASYNC_TASK_WAIT_OUTPUT,
    E_ASYNC_TASK_WAIT_OUTPUT_SIZE,
    bool:E_ASYNC_TASK_WAIT_IN_FRAME
};

static enum E_ASYNC_TASK_LINK_DATA {
    E_ASYNC_TASK_LINK_NEXT,
    AsyncTask:E_ASYNC_TASK_LINK_TARGET,
    E_ASYNC_TASK_LINK_INDEX,
    bool:E_ASYNC_TASK_LINK_HOLD
};

static enum E_ASYNC_TASK_SITE_DATA {
    E_ASYNC_TASK_SITE_RETURN,
    E_ASYNC_TASK_SITE_ADDRESS
};

static stock
    SSI@asyncTask[MAX_ASYNC_TASKS][E_ASYNC_TASK_DATA],
    SSI@asyncWait[MAX_ASYNC_TASK_WAITS][E_ASYNC_TASK_WAIT_DATA],
    SSI@asyncImage[MAX_ASYNC_TASK_WAITS][SSI_ASYNC_CELLS],
    SSI@asyncSite[SSI_ASYNC_SITES][E_ASYNC_TASK_SITE_DATA],
    SSI@asyncArray[SSI_ASYNC_ARRAYS][SSI_ASYNC_ARRAY_CELLS],
    SSI@asyncArrayFree[SSI_ASYNC_ARRAYS],
    SSI@asyncLink[SSI_ASYNC_LINKS][E_ASYNC_TASK_LINK_DATA],
    SSI@asyncLinkFree[SSI_ASYNC_LINKS],
    AsyncTaskSlot:SSI@asyncFree[_:MAX_ASYNC_TASKS],
    SSI@asyncWaitFree[MAX_ASYNC_TASK_WAITS],
    SSI@asyncOwnerHead[SSI_ASYNC_OWNER_GROUPS],
    SSI@asyncFreeCount,
    SSI@asyncWaitFreeCount,
    SSI@asyncArrayFreeCount,
    SSI@asyncLinkFreeCount,
    SSI@asyncTaskHigh,
    SSI@asyncWaitHigh,
    SSI@asyncArrayHigh,
    SSI@asyncLinkHigh
;

static stock
    Collection:AsyncTaskLoose<MAX_ASYNC_TASKS>
;

#define AsyncTaskLoose:SSI@tag AsyncTaskSlot:

static enum {
    SSI_ASYNC_TASKS           = _:MAX_ASYNC_TASKS,
    SSI_ASYNC_WAITS           = MAX_ASYNC_TASK_WAITS,
    SSI_ASYNC_TICKET_LIMIT    = cellmax - _:MAX_ASYNC_TASKS,
    SSI_ASYNC_SPAN_MAX        = SSI_ASYNC_CELLS * 4,
    SSI_ASYNC_SITE_MASK       = SSI_ASYNC_SITES - 1,
    SSI_ASYNC_FRESH_CELL      = _:SSI_ASYNC_FRESH,
    SSI_ASYNC_RESULT_AT       = _:E_ASYNC_TASK_RESULT * 4,
    SSI_ASYNC_DONE_AT         = _:E_ASYNC_TASK_DONE * 4,
    SSI_ASYNC_ONCE_AT         = _:E_ASYNC_TASK_ONCE * 4,
    SSI_ASYNC_OWNED_AT        = _:E_ASYNC_TASK_OWNED * 4,
    SSI_ASYNC_FIRST_AT        = _:E_ASYNC_TASK_FIRST * 4,
    SSI_ASYNC_LAST_AT         = _:E_ASYNC_TASK_LAST * 4,
    SSI_ASYNC_ARRAY_AT        = _:E_ASYNC_TASK_ARRAY * 4,
    SSI_ASYNC_LINKS_AT        = _:E_ASYNC_TASK_LINKS * 4,
    SSI_ASYNC_RETURN_AT       = _:E_ASYNC_TASK_WAIT_RETURN * 4,
    SSI_ASYNC_LOCALS_AT       = _:E_ASYNC_TASK_WAIT_LOCALS * 4,
    SSI_ASYNC_ARGS_AT         = _:E_ASYNC_TASK_WAIT_ARGS * 4,
    SSI_ASYNC_BELOW_AT        = _:E_ASYNC_TASK_WAIT_BELOW * 4,
    SSI_ASYNC_ADDRESS_AT      = _:E_ASYNC_TASK_WAIT_ADDRESS * 4,
    SSI_ASYNC_OUTPUT_SIZE_AT  = _:E_ASYNC_TASK_WAIT_OUTPUT_SIZE * 4,
    SSI_ASYNC_SITE_ADDRESS_AT = _:E_ASYNC_TASK_SITE_ADDRESS * 4
};

#assert _:E_ASYNC_TASK_TICKET == 0
#assert _:E_ASYNC_TASK_WAIT_NEXT == 0
#assert _:E_ASYNC_TASK_SITE_RETURN == 0

static stock
    bool:SSI@asyncSweeping,
    SSI@asyncYield,
    SSI@asyncPatchSave,
    SSI@asyncPatchResume,
    SSI@asyncJumpReturn,
    SSI@asyncJumpLocals,
    SSI@asyncJumpResult,
    AsyncTask:SSI@asyncOutputTask,
    SSI@asyncOutput,
    SSI@asyncOutputSize,
    AsyncTaskSlot:SSI@asyncResumeSlot
;

/**
 * # Functions
 */

/**
 * @brief      Make an async task, not done yet.
 *
 * An async task made once is deleted when a function takes its result: the
 * functions waiting for it when it gets the result, or the first `await` after.
 *
 * @param      once  Whether it is deleted once its result is taken.
 *
 * @return     - the async task
 *             - `INVALID_ASYNC_TASK` when `MAX_ASYNC_TASKS` exist
 */
forward AsyncTask:AsyncTask_New(bool:once = false);

#if defined _PawnPlus_included
    #pragma warning push
    #pragma warning disable 201
#endif

/**
 * @brief      Declare a function that gives an async task: the async task of
 *             the call at its first `await`, or an async task done already when
 *             it returns first.
 *
 *     async AsyncTask:LoadMoney(playerid) {
 *         return async 0;
 *     }
 *
 * The end of the function gives the async task the result `0`.
 */
#define async%9\32;%0(%1) %0(%1) for (new AsyncTask:SSI@self = SSI_ASYNC_FRESH; ; SSI@Async_End(SSI@self))

/**
 * @brief      Give the async task of an async function its result, and return.
 *             `async_string` gives it a string and `async_array` an array, as
 *             `AsyncTask_SetResultString` and `AsyncTask_SetResultArray` do.
 *
 *     return async money;
 *     return async_string name;
 */
#define return%8\32;async%9\32;%0; return SSI@AsyncReturn%9_(SSI@self,%0);
#define SSI@AsyncReturn_(%0,%1) SSI@Async_Return(%0,_:(%1))
#define SSI@AsyncReturn_string_(%0,%1) SSI@Async_ReturnString(%0,%1)
#define SSI@AsyncReturn_array_(%0,%1) SSI@Async_ReturnArray(%0,%1)

/**
 * @brief      Give an async task its result, and go on with every function
 *             waiting for it, in the order they started waiting.
 *
 * @param      asyncTask  The async task.
 * @param      result     Its result.
 *
 * @return     - `true` the async task is done
 *             - `false` it is not an async task, or it was done already
 */
forward bool:AsyncTask_SetResult(AsyncTask:asyncTask, SSI_TAGS:result);

/**
 * @brief      Give an async task an array as its result, and go on with every
 *             function waiting for it. The result in a cell is its first cell,
 *             as in PawnPlus.
 *
 * @param      asyncTask  The async task.
 * @param      result     The array, of at most `SSI_ASYNC_ARRAY_CELLS` cells.
 * @param      size       Cells of `result`.
 *
 * @return     - `true` the async task is done
 *             - `false` it is not an async task, it was done already, the array
 *               is too long or `SSI_ASYNC_ARRAYS` are kept
 */
forward bool:AsyncTask_SetResultArray(AsyncTask:asyncTask, const SSI_TAGS:result[], size = sizeof (result));

/**
 * @brief      Give an async task a string as its result, and go on with every
 *             function waiting for it. The result in a cell is its first
 *             character, as in PawnPlus.
 *
 * @param      asyncTask  The async task.
 * @param      result     The string, packed or not, shorter than
 *                        `SSI_ASYNC_ARRAY_CELLS`.
 *
 * @return     - `true` the async task is done
 *             - `false` it is not an async task, it was done already, the
 *               string is too long or `SSI_ASYNC_ARRAYS` are kept
 */
forward bool:AsyncTask_SetResultString(AsyncTask:asyncTask, const result[]);

/**
 * @brief      The string or the array an async task that is done has as its
 *             result. A string is cut to fit and ends in `EOS`.
 *
 * @param      asyncTask  The async task.
 * @param      output     Array for it.
 * @param      size       Size of `output`.
 *
 * @return     - the length of the string or the cells of the array written
 *             - `0` it is not done, or has neither
 */
forward AsyncTask_GetResultArray(AsyncTask:asyncTask, SSI_TAGS:output[], size = sizeof (output));

/**
 * @brief      `AsyncTask_GetResultArray` for a string, as PawnPlus has both.
 *
 * @param      asyncTask  The async task.
 * @param      output     Array for it.
 * @param      size       Size of `output`.
 *
 * @return     - the length of the string or the cells of the array written
 *             - `0` it is not done, or has neither
 */
forward AsyncTask_GetResultString(AsyncTask:asyncTask, output[], size = sizeof (output));

/**
 * @brief      Wait for an async task in the function this is written in.
 *
 * An async task that is done gives its result at once. Otherwise the function
 * is saved and returns, and goes on from here once the async task has its
 * result. Waiting for something that is not an async task, as
 * `INVALID_ASYNC_TASK` when `MAX_ASYNC_TASKS` exist, stops the callback with an
 * error, as the other refusals do.
 *
 * @param      asyncTask  The async task.
 *
 * @return     - the result of the async task
 */
forward AsyncTask_Await(AsyncTask:asyncTask);

/**
 * @brief      Wait for the async task of a call in the function this is written
 *             in, with an owner between angle brackets or none.
 *
 *     new const
 *         money = await LoadMoney(accountid)
 *     ;
 *
 *     await<playerid> SavePlayer(playerid);
 *
 * It is `AsyncTask_Await` of the call, with `AsyncTask_Own` when there is an
 * owner.
 */
#define await%9\32;%0(%1) AsyncTask_Await(SSI@AwaitOwner%9_(%0(%1)))
#define SSI@AwaitOwner_(%0) %0
#define SSI@AwaitOwner<%0>_(%1) AsyncTask_Own(%0,%1)

/**
 * @brief      `await` that also fills an array with the string or the array the
 *             async task gets when the function goes on, as in PawnPlus.
 *
 *     new
 *         name[MAX_PLAYER_NAME + 1]
 *     ;
 *
 *     await_str(name) FetchCharacterName(characterid);
 *     await_arr(scores)<playerid> FetchScores(playerid);
 *
 * The array is a local of the function that waits or a global, and an owner
 * goes after it as for `await`. The async task knows whether it got a string,
 * cut to fit and ended in `EOS`, or cells, so `await_str` and `await_arr` do
 * the same. The `await` gives the result in a cell, the first cell of the array
 * or the first character of the string, as `task_await` does in PawnPlus.
 */
#define await_arr(%0)%9\32;%1(%2) AsyncTask_AwaitArray(SSI@AwaitOwner%9_(%1(%2)),%0)
#define await_str(%0)%9\32;%1(%2) AsyncTask_AwaitString(SSI@AwaitOwner%9_(%1(%2)),%0)

#if defined _PawnPlus_included
    #pragma warning pop
#endif

/**
 * @brief      `AsyncTask_Await` that fills an array with the string or the
 *             array the async task gets.
 *
 * @param      asyncTask  The async task.
 * @param      output     A local of the function that waits, or a global.
 *
 * @return     - the result of the async task
 */
forward AsyncTask_AwaitArray(AsyncTask:asyncTask, SSI_TAGS:output[]);
#define AsyncTask_AwaitArray(%0,%1) AsyncTask_Await(SSI@Async_Output(%0,%1,sizeof(%1)))

/**
 * @brief      `AsyncTask_AwaitArray` for a string, as PawnPlus has both.
 *
 * @param      asyncTask  The async task.
 * @param      output     A local of the function that waits, or a global.
 *
 * @return     - the result of the async task
 */
forward AsyncTask_AwaitString(AsyncTask:asyncTask, output[]);
#define AsyncTask_AwaitString(%0,%1) AsyncTask_Await(SSI@Async_Output(%0,%1,sizeof(%1)))

/**
 * @brief      Set what the next `await` returns to the caller of its function
 *             when it waits. An async function gives its async task instead.
 *
 * @param      value  The value, `0` when this is not called.
 */
forward AsyncTask_Yield(SSI_TAGS:value);

/**
 * @brief      Keep an async task made once, so it stays until
 *             `AsyncTask_Delete`.
 *
 * @param      asyncTask  The async task.
 *
 * @return     - `true` it is kept
 *             - `false` it is not an async task
 */
forward bool:AsyncTask_Keep(AsyncTask:asyncTask);

/**
 * @brief      Give an async task an owner: the async task is deleted, and the
 *             functions waiting for it never go on, when the owner goes.
 *
 * The tag of the owner tells what it is. Without one it is a player, gone when
 * they leave. `Vehicle:`, `Object:` and `Pickup:` go with `DestroyVehicle`,
 * `DestroyObject` and `DestroyPickup`. With the streamer included before this
 * file and `STREAMER_ENABLE_TAGS`, its items are owners too: `DynamicObject:`,
 * `DynamicArea:` and the rest go with their `DestroyDynamic*`,
 * `DestroyAllDynamic*` and `Streamer_DestroyAllItems`. A library with a tag of
 * its own calls `AsyncTask_FreeOwned` when it destroys one.
 *
 * @param      owner      The owner, as `EBC` takes it.
 * @param      asyncTask  The async task.
 *
 * @return     - the async task
 */
forward AsyncTask:AsyncTask_Own(owner, AsyncTask:asyncTask);
#define AsyncTask_Own(%0,%1) SSI@Async_Own(_:(%0),tagof(%0),%1)
#define SSI@Async_Own(_:(%0:%1),%2,%3) SSI@Async_Own(_:%0:(%1),tagof(%0:),%3)

/**
 * @brief      Delete every async task of an owner, as when it is destroyed. A
 *             library calls it for the owners of its own tag.
 *
 * @param      owner  The owner, as `AsyncTask_Own` takes it.
 *
 * @return     - how many were deleted
 */
forward AsyncTask_FreeOwned(owner);
#define AsyncTask_FreeOwned(%0) SSI@Async_FreeOwned(_:(%0),tagof(%0))
#define SSI@Async_FreeOwned(_:(%0:%1),%2) SSI@Async_FreeOwned(_:%0:(%1),tagof(%0:))

/**
 * @brief      An async task that gets its result when every async task given
 *             has one, so several run at the same time and a function goes on
 *             after all.
 *
 *     await AsyncTask_All(LoadRanks(), LoadMembers(), LoadBanks());
 *
 * The `AsyncTask_All` holds the async tasks made once that are done, so each
 * result is read with `AsyncTask_Result` after the `await` until the function
 * waits again. An async task deleted before it gets a result deletes the
 * `AsyncTask_All` too, so the functions waiting for it never go on, as for the
 * async task. A value that is not an async task fails as for `AsyncTask_Await`.
 *
 * @param      ...  The async tasks.
 *
 * @return     - the async task, made once, that gets `0`
 *             - `INVALID_ASYNC_TASK` when `MAX_ASYNC_TASKS` exist
 */
forward AsyncTask:AsyncTask_All(AsyncTask:...);

/**
 * @brief      An async task that gets its result when the first of the async
 *             tasks given has one: the place of that async task among them,
 *             from `0`.
 *
 *     new const
 *         first = await AsyncTask_Any(AskToJoin(firstid), AskToJoin(secondid))
 *     ;
 *
 *     switch (first) {
 *         case 0: {
 *             // the first player answered before
 *         }
 *         case 1: {
 *             // the second one did
 *         }
 *     }
 *
 * Results stay readable as for `AsyncTask_All`, and an async task done already
 * ends it at once. The `AsyncTask_Any` is deleted when every async task given
 * is.
 *
 * @param      ...  The async tasks.
 *
 * @return     - the async task, made once, that gets the place of the first
 *               async task done, `-1` when none was given
 *             - `INVALID_ASYNC_TASK` when `MAX_ASYNC_TASKS` exist
 */
forward AsyncTask:AsyncTask_Any(AsyncTask:...);

/**
 * @brief      Whether an async task exists.
 *
 * @param      asyncTask  The async task.
 */
forward bool:AsyncTask_IsValid(AsyncTask:asyncTask);

/**
 * @brief      Whether an async task has its result.
 *
 * @param      asyncTask  The async task.
 */
forward bool:AsyncTask_IsDone(AsyncTask:asyncTask);

/**
 * @brief      The result of an async task that is done.
 *
 * @param      asyncTask  The async task.
 *
 * @return     - the result
 *             - `0` when it is not done, or not an async task
 */
forward AsyncTask_Result(AsyncTask:asyncTask);

/**
 * @brief      Delete an async task. The functions waiting for it never go on.
 *
 * @param      asyncTask  The async task.
 *
 * @return     - `true` it was deleted
 *             - `false` it is not an async task
 */
forward bool:AsyncTask_Delete(AsyncTask:asyncTask);

/**
 * @brief      How many async tasks exist.
 */
forward AsyncTask_Count();

/**
 * @brief      How many functions are waiting for an async task.
 */
forward AsyncTask_Waiting();

/**
 * # Internal
 */

forward @SSI_AsyncSweep();

static stock AsyncTaskSlot:SSI_AsyncSlotInternal(AsyncTask:asyncTask) {
    if (_:asyncTask < _:MAX_ASYNC_TASKS) {
        return INVALID_ASYNC_TASK_SLOT;
    }

    new const
        AsyncTaskSlot:slot = AsyncTaskSlot:(_:asyncTask % _:MAX_ASYNC_TASKS)
    ;

    if (SSI@asyncTask[slot][E_ASYNC_TASK_TICKET] != _:asyncTask) {
        return INVALID_ASYNC_TASK_SLOT;
    }

    return slot;
}

static stock SSI_AsyncUnownInternal(AsyncTaskSlot:slot) {
    new const
        prev = SSI@asyncTask[slot][E_ASYNC_TASK_OWNER_PREV],
        next = SSI@asyncTask[slot][E_ASYNC_TASK_OWNER_NEXT]
    ;

    if (prev == 0) {
        SSI@asyncOwnerHead[(SSI@asyncTask[slot][E_ASYNC_TASK_OWNER] ^ SSI@asyncTask[slot][E_ASYNC_TASK_OWNER_TAG]) & (SSI_ASYNC_OWNER_GROUPS - 1)] = next;
    } else {
        SSI@asyncTask[AsyncTaskSlot:(prev - 1)][E_ASYNC_TASK_OWNER_NEXT] = next;
    }

    if (next != 0) {
        SSI@asyncTask[AsyncTaskSlot:(next - 1)][E_ASYNC_TASK_OWNER_PREV] = prev;
    }

    SSI@asyncTask[slot][E_ASYNC_TASK_OWNED] = false;
}

static stock SSI_AsyncFreeInternal(AsyncTaskSlot:slot) {
    if (SSI@asyncTask[slot][E_ASYNC_TASK_OWNED]) {
        SSI_AsyncUnownInternal(slot);
    }

    if (SSI@asyncTask[slot][E_ASYNC_TASK_LOOSE]) {
        SSI@asyncTask[slot][E_ASYNC_TASK_LOOSE] = false;
        Collection_Remove(AsyncTaskLoose, slot);
    }

    if (SSI@asyncTask[slot][E_ASYNC_TASK_FIRST] != 0) {
        for (new next = SSI@asyncTask[slot][E_ASYNC_TASK_FIRST]; next != 0; next = SSI@asyncWait[next - 1][E_ASYNC_TASK_WAIT_NEXT]) {
            SSI@asyncWait[next - 1][E_ASYNC_TASK_WAIT_OUTPUT_SIZE] = 0;
            SSI@asyncWaitFree[SSI@asyncWaitFreeCount++] = next - 1;
        }

        SSI@asyncTask[slot][E_ASYNC_TASK_FIRST] = 0;
        SSI@asyncTask[slot][E_ASYNC_TASK_LAST]  = 0;
    }

    if (SSI@asyncTask[slot][E_ASYNC_TASK_ARRAY] != 0) {
        SSI@asyncArrayFree[SSI@asyncArrayFreeCount++] = SSI@asyncTask[slot][E_ASYNC_TASK_ARRAY] - 1;
        SSI@asyncTask[slot][E_ASYNC_TASK_ARRAY] = 0;
    }

    SSI@asyncTask[slot][E_ASYNC_TASK_TICKET] = -SSI@asyncTask[slot][E_ASYNC_TASK_TICKET];
    SSI@asyncTask[slot][E_ASYNC_TASK_HELD]   = 0;
    SSI@asyncFree[SSI@asyncFreeCount++] = slot;

    if (SSI@asyncTask[slot][E_ASYNC_TASK_LINKS] != 0) {
        SSI_AsyncLinksInternal(slot, false);
    }
}

static stock SSI_AsyncLooseInternal(AsyncTaskSlot:slot) {
    SSI@asyncTask[slot][E_ASYNC_TASK_LOOSE] = true;
    Collection_Add(AsyncTaskLoose, slot);

    if (!SSI@asyncSweeping) {
        SSI@asyncSweeping = true;
        SetTimer("@SSI_AsyncSweep", 0, false);
    }
}

static stock SSI_AsyncHoldInternal(AsyncTaskSlot:slot, AsyncTaskSlot:joined, link) {
    SSI@asyncLink[link][E_ASYNC_TASK_LINK_NEXT]   = SSI@asyncTask[joined][E_ASYNC_TASK_LINKS];
    SSI@asyncLink[link][E_ASYNC_TASK_LINK_TARGET] = AsyncTask:SSI@asyncTask[slot][E_ASYNC_TASK_TICKET];
    SSI@asyncLink[link][E_ASYNC_TASK_LINK_HOLD]   = true;
    SSI@asyncTask[joined][E_ASYNC_TASK_LINKS]     = link + 1;
    SSI@asyncTask[slot][E_ASYNC_TASK_ONCE]        = false;
    SSI@asyncTask[slot][E_ASYNC_TASK_HELD]        += 1;

    if (SSI@asyncTask[slot][E_ASYNC_TASK_LOOSE]) {
        SSI@asyncTask[slot][E_ASYNC_TASK_LOOSE] = false;
        Collection_Remove(AsyncTaskLoose, slot);
    }
}

static stock SSI_AsyncLinksInternal(AsyncTaskSlot:slot, bool:done) {
    new const
        ticket = SSI@asyncTask[slot][E_ASYNC_TASK_TICKET]
    ;

    new
        next = SSI@asyncTask[slot][E_ASYNC_TASK_LINKS]
    ;

    SSI@asyncTask[slot][E_ASYNC_TASK_LINKS] = 0;

    while (next != 0) {
        new const
            link = next - 1,
            AsyncTask:target = SSI@asyncLink[link][E_ASYNC_TASK_LINK_TARGET],
            index = SSI@asyncLink[link][E_ASYNC_TASK_LINK_INDEX],
            AsyncTaskSlot:other = SSI_AsyncSlotInternal(target)
        ;

        next = SSI@asyncLink[link][E_ASYNC_TASK_LINK_NEXT];

        if (other == INVALID_ASYNC_TASK_SLOT) {
            SSI@asyncLinkFree[SSI@asyncLinkFreeCount++] = link;

            continue;
        }

        if (SSI@asyncLink[link][E_ASYNC_TASK_LINK_HOLD]) {
            SSI@asyncLinkFree[SSI@asyncLinkFreeCount++] = link;

            if (SSI@asyncTask[other][E_ASYNC_TASK_HELD] != 0 && --SSI@asyncTask[other][E_ASYNC_TASK_HELD] == 0) {
                SSI_AsyncLooseInternal(other);
            }

            continue;
        }

        if (SSI@asyncTask[other][E_ASYNC_TASK_DONE]) {
            SSI@asyncLinkFree[SSI@asyncLinkFreeCount++] = link;

            continue;
        }

        if (SSI@asyncTask[other][E_ASYNC_TASK_ANY]) {
            SSI@asyncLinkFree[SSI@asyncLinkFreeCount++] = link;

            if (done) {
                AsyncTask_SetResult(target, index);
            } else if (--SSI@asyncTask[other][E_ASYNC_TASK_REMAINING] == 0) {
                SSI_AsyncFreeInternal(other);
            }

            continue;
        }

        if (!done) {
            SSI@asyncLinkFree[SSI@asyncLinkFreeCount++] = link;
            SSI_AsyncFreeInternal(other);
        } else if (--SSI@asyncTask[other][E_ASYNC_TASK_REMAINING] == 0) {
            SSI@asyncLinkFree[SSI@asyncLinkFreeCount++] = link;
            AsyncTask_SetResult(target, 0);
        } else if (SSI@asyncTask[slot][E_ASYNC_TASK_TICKET] == ticket && (SSI@asyncTask[slot][E_ASYNC_TASK_ONCE] || SSI@asyncTask[slot][E_ASYNC_TASK_HELD] != 0)) {
            SSI_AsyncHoldInternal(slot, other, link);
        } else {
            SSI@asyncLinkFree[SSI@asyncLinkFreeCount++] = link;
        }
    }
}

static stock AsyncTask:SSI_AsyncJoinInternal(bool:any, frame) {
    new const
        count = SSI@Amx_Read(frame + 8) / 4
    ;

    new
        pending,
        held
    ;

    for (new i; i != count; ++i) {
        new const
            AsyncTask:asyncTask = AsyncTask:SSI@Amx_Read(SSI@Amx_Read(frame + 12 + i * 4)),
            AsyncTaskSlot:input = SSI_AsyncSlotInternal(asyncTask)
        ;

        if (input == INVALID_ASYNC_TASK_SLOT) {
            return AsyncTask:SSI_AsyncFailInternal("AsyncTask_All or AsyncTask_Any of something that is not an async task", _:asyncTask);
        }

        if (!SSI@asyncTask[input][E_ASYNC_TASK_DONE]) {
            ++pending;
        } else if (any) {
            new const
                AsyncTask:joined = AsyncTask_New(true)
            ;

            AsyncTask_SetResult(joined, i);

            return joined;
        } else if (SSI@asyncTask[input][E_ASYNC_TASK_ONCE] || SSI@asyncTask[input][E_ASYNC_TASK_HELD] != 0) {
            ++held;
        }
    }

    if (pending + held > SSI@asyncLinkFreeCount + SSI_ASYNC_LINKS - SSI@asyncLinkHigh) {
        return AsyncTask:SSI_AsyncFailInternal("SSI_ASYNC_LINKS async tasks are joined already", SSI_ASYNC_LINKS);
    }

    new const
        AsyncTask:joined = AsyncTask_New(true)
    ;

    if (joined == INVALID_ASYNC_TASK) {
        return INVALID_ASYNC_TASK;
    }

    if (pending == 0) {
        AsyncTask_SetResult(joined, any ? -1 : 0);

        return joined;
    }

    new const
        AsyncTaskSlot:slot = AsyncTaskSlot:(_:joined % _:MAX_ASYNC_TASKS)
    ;

    SSI@asyncTask[slot][E_ASYNC_TASK_ANY]       = any;
    SSI@asyncTask[slot][E_ASYNC_TASK_REMAINING] = pending;

    for (new i; i != count; ++i) {
        new const
            AsyncTaskSlot:input = AsyncTaskSlot:(SSI@Amx_Read(SSI@Amx_Read(frame + 12 + i * 4)) % _:MAX_ASYNC_TASKS),
            bool:done = SSI@asyncTask[input][E_ASYNC_TASK_DONE]
        ;

        if (done && !SSI@asyncTask[input][E_ASYNC_TASK_ONCE] && SSI@asyncTask[input][E_ASYNC_TASK_HELD] == 0) {
            continue;
        }

        new const
            link = (SSI@asyncLinkFreeCount != 0) ? SSI@asyncLinkFree[--SSI@asyncLinkFreeCount] : SSI@asyncLinkHigh++
        ;

        if (done) {
            SSI_AsyncHoldInternal(input, slot, link);

            continue;
        }

        SSI@asyncLink[link][E_ASYNC_TASK_LINK_NEXT]   = SSI@asyncTask[input][E_ASYNC_TASK_LINKS];
        SSI@asyncLink[link][E_ASYNC_TASK_LINK_TARGET] = joined;
        SSI@asyncLink[link][E_ASYNC_TASK_LINK_INDEX]  = i;
        SSI@asyncLink[link][E_ASYNC_TASK_LINK_HOLD]   = false;
        SSI@asyncTask[input][E_ASYNC_TASK_LINKS]      = link + 1;
    }

    return joined;
}

static stock SSI_AsyncFillInternal(AsyncTaskSlot:slot, address, size) {
    new const
        block = SSI@asyncTask[slot][E_ASYNC_TASK_ARRAY] - 1
    ;

    if (size <= 0) {
        return 0;
    }

    if (block == -1) {
        return 0;
    }

    new const
        held = SSI@asyncTask[slot][E_ASYNC_TASK_ARRAY_SIZE]
    ;

    if (SSI@asyncTask[slot][E_ASYNC_TASK_STRING]) {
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

static stock SSI_AsyncWhereInternal(below, span) {
    if (below <= SSI@asyncOutput < below + span) {
        return 1;
    }

    if (SSI@asyncOutput >= __emit(lctrl 2)) {
        return -1;
    }

    return 0;
}

static stock SSI_AsyncKeepArrayInternal(AsyncTaskSlot:slot) {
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

    SSI@asyncTask[slot][E_ASYNC_TASK_ARRAY] = block + 1;

    return block;
}

static stock SSI_AsyncFailInternal(const reason[], value) {
    new
        none[1]
    ;

    SSI@asyncOutputTask = AsyncTask:0;
    printf("[async] %s (%i)", reason, value);

    return none[value | 1];
}

static stock SSI_AsyncPriOpInternal(cell) {
    switch (SSI@Amx_Opcode(cell)) {
        case SSI_OP_ADD, SSI_OP_SUB, SSI_OP_SUB_ALT, SSI_OP_SMUL, SSI_OP_UMUL: {
            return 0;
        }
        case SSI_OP_AND, SSI_OP_OR, SSI_OP_XOR, SSI_OP_SHL, SSI_OP_SHR, SSI_OP_SSHR: {
            return 0;
        }
        case SSI_OP_NOT, SSI_OP_NEG, SSI_OP_INVERT, SSI_OP_ZERO_PRI, SSI_OP_INC_PRI, SSI_OP_DEC_PRI: {
            return 0;
        }
        case SSI_OP_EQ, SSI_OP_NEQ, SSI_OP_SLESS, SSI_OP_SLEQ, SSI_OP_SGRTR, SSI_OP_SGEQ: {
            return 0;
        }
        case SSI_OP_ADD_C, SSI_OP_SMUL_C, SSI_OP_CONST_PRI, SSI_OP_EQ_C_PRI, SSI_OP_SHL_C_PRI, SSI_OP_SHR_C_PRI: {
            return 1;
        }
    }

    return -1;
}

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

        if (cell == SSI@amxOpcode[SSI_OP_STOR_I]) {
            return alt;
        }

        if (cell == SSI@amxOpcode[SSI_OP_STRB_I]) {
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

        if (cell == SSI@amxOpcode[SSI_OP_PUSH_C]) {
            switch (SSI@Amx_Opcode(SSI@Amx_Read(address + 8 + SSI@amxCode))) {
                case SSI_OP_CALL, SSI_OP_SYSREQ_C, SSI_OP_SYSREQ_D: {
                    return SSI@Amx_Read(address + 4 + SSI@amxCode) / 4 - pushed;
                }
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
    if (SSI@asyncWait[wait][E_ASYNC_TASK_WAIT_ADDRESS] != -1) {
        new const
            stored = SSI@asyncWait[wait][E_ASYNC_TASK_WAIT_ADDRESS],
            below  = SSI@asyncWait[wait][E_ASYNC_TASK_WAIT_BELOW]
        ;

        if (below <= SSI@asyncImage[wait][stored] < below + span) {
            SSI@asyncImage[wait][stored] += top - span - below;
        }
    }

    if (SSI@asyncWait[wait][E_ASYNC_TASK_WAIT_OUTPUT_SIZE] != 0) {
        new const
            output = SSI@asyncWait[wait][E_ASYNC_TASK_WAIT_OUTPUT]
        ;

        SSI_AsyncFillInternal(SSI@asyncResumeSlot, SSI@asyncWait[wait][E_ASYNC_TASK_WAIT_IN_FRAME] ? image + output : output, SSI@asyncWait[wait][E_ASYNC_TASK_WAIT_OUTPUT_SIZE]);
        SSI@asyncWait[wait][E_ASYNC_TASK_WAIT_OUTPUT_SIZE] = 0;
    }

    __emit(jump resume_copy);
}

#if defined _streamer_included && defined STREAMER_ENABLE_TAGS
    static stock SSI_AsyncFreeGoneInternal(type) {
        for (new group; group != SSI_ASYNC_OWNER_GROUPS; ++group) {
            new
                next
            ;

            for (new at = SSI@asyncOwnerHead[group]; at != 0; at = next) {
                new const
                    AsyncTaskSlot:slot = AsyncTaskSlot:(at - 1),
                    owner = SSI@asyncTask[slot][E_ASYNC_TASK_OWNER],
                    tag = SSI@asyncTask[slot][E_ASYNC_TASK_OWNER_TAG]
                ;

                new
                    bool:gone
                ;

                next = SSI@asyncTask[slot][E_ASYNC_TASK_OWNER_NEXT];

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

                if (gone && SSI@asyncTask[slot][E_ASYNC_TASK_OWNED]) {
                    SSI_AsyncFreeInternal(slot);
                }
            }
        }
    }
#endif

/**
 * # External
 */

stock AsyncTask:AsyncTask_New(bool:once = false) {
    new
        AsyncTaskSlot:slot,
        row,
        ticket
    ;

    __emit(
        load.pri SSI@asyncFreeCount,
        jzer async_task_new_high,
        dec.pri,
        stor.pri SSI@asyncFreeCount,
        const.alt SSI@asyncFree,
        lidx,
        stor.s.pri slot,
        jump async_task_new_slot
    );

async_task_new_high:
    __emit(
        load.pri SSI@asyncTaskHigh,
        const.alt SSI_ASYNC_TASKS,
        jeq async_task_new_full,
        inc SSI@asyncTaskHigh,
        stor.s.pri slot
    );

async_task_new_slot:
    __emit(
        load.s.pri slot,
        const.alt SSI@asyncTask,
        idxaddr,
        move.alt,
        load.i,
        add,
        stor.s.pri row,
        load.i,
        neg,
        jzer async_task_new_first,
        const.alt SSI_ASYNC_TICKET_LIMIT,
        jsgrtr async_task_new_first,
        add.c SSI_ASYNC_TASKS,
        stor.s.pri ticket,
        jump async_task_new_ticket
    );

async_task_new_first:
    __emit(
        load.s.pri slot,
        add.c SSI_ASYNC_TASKS,
        stor.s.pri ticket
    );

async_task_new_ticket:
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

    return AsyncTask:ticket;

async_task_new_full:
    return INVALID_ASYNC_TASK;
}

stock bool:AsyncTask_SetResult(AsyncTask:asyncTask, SSI_TAGS:result) {
    new
        AsyncTaskSlot:slot,
        row,
        wait,
        resumed
    ;

    __emit(
        load.s.pri asyncTask,
        const.alt SSI_ASYNC_TASKS,
        jsless set_result_none,
        load.s.alt asyncTask,
        const.pri SSI_ASYNC_TASKS,
        sdiv.alt,
        move.pri,
        stor.s.pri slot,
        const.alt SSI@asyncTask,
        idxaddr,
        move.alt,
        load.i,
        add,
        stor.s.pri row,
        load.i,
        load.s.alt asyncTask,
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
        load.s.alt asyncTask,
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

    if (SSI@asyncTask[slot][E_ASYNC_TASK_TICKET] != _:asyncTask) {
        return true;
    }

    __emit(jump set_result_next);

set_result_none:
    return false;
}

stock AsyncTask_Await(AsyncTask:asyncTask) {
    new
        AsyncTaskSlot:slot,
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
        load.s.pri asyncTask,
        const.alt SSI_ASYNC_TASKS,
        jsless await_invalid,
        load.s.alt asyncTask,
        const.pri SSI_ASYNC_TASKS,
        sdiv.alt,
        move.pri,
        stor.s.pri slot,
        const.alt SSI@asyncTask,
        idxaddr,
        move.alt,
        load.i,
        add,
        stor.s.pri row,
        load.i,
        load.s.alt asyncTask,
        jneq await_invalid,
        load.s.pri row,
        add.c SSI_ASYNC_DONE_AT,
        load.i,
        jzer await_wait,
        zero.pri,
        stor.pri SSI@asyncYield,
        load.pri SSI@asyncOutputTask,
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
        load.pri SSI@asyncOutputTask,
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
        call AsyncTask_New,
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
    return SSI_AsyncFailInternal("await on something that is not an async task", _:asyncTask);

await_output:
    if (SSI@asyncOutputTask == asyncTask) {
        outer = __emit(load.s.pri 0);
        below = __emit(lctrl 5) + 16;
        args  = SSI@Amx_Read(outer + 8);

        if (args < 0) {
            args = SSI@Amx_Read(SSI@Amx_Read(outer) + 8);
        }

        if (SSI_AsyncWhereInternal(below, outer - below + args + 12) == -1) {
            SSI@asyncOutputTask = AsyncTask:0;

            return SSI_AsyncFailInternal("the array of await_arr or await_str is not of the function that waits", SSI@asyncOutput);
        }

        SSI_AsyncFillInternal(slot, SSI@asyncOutput, SSI@asyncOutputSize);
    }

    SSI@asyncOutputTask = AsyncTask:0;
    __emit(jump await_taken);

await_pending:
    if (SSI@asyncOutputTask == asyncTask) {
        new const
            where = SSI_AsyncWhereInternal(below, span)
        ;

        if (where == -1) {
            SSI@asyncOutputTask = AsyncTask:0;
            SSI@asyncWaitFree[SSI@asyncWaitFreeCount++] = wait;

            return SSI_AsyncFailInternal("the array of await_arr or await_str is not of the function that waits", SSI@asyncOutput);
        }

        SSI@asyncWait[wait][E_ASYNC_TASK_WAIT_OUTPUT]      = (where == 1) ? SSI@asyncOutput - below : SSI@asyncOutput;
        SSI@asyncWait[wait][E_ASYNC_TASK_WAIT_IN_FRAME]    = (where == 1);
        SSI@asyncWait[wait][E_ASYNC_TASK_WAIT_OUTPUT_SIZE] = SSI@asyncOutputSize;
    }

    SSI@asyncOutputTask = AsyncTask:0;
    __emit(jump await_linking);

await_init:
    SSI@Amx_Ready();
    SSI@asyncPatchResume = SSI@Amx_Operand(__addressof(SSI_AsyncResumeInternal), SSI_OP_MOVS);

    if (SSI@asyncPatchResume == 0) {
        return SSI_AsyncFailInternal("the code that resumes a function is not as SSI\\async expects", 0);
    }

    SSI@asyncPatchSave = SSI@Amx_Operand(__addressof(AsyncTask_Await), SSI_OP_MOVS);

    if (SSI@asyncPatchSave == 0) {
        return SSI_AsyncFailInternal("the code of AsyncTask_Await is not as SSI\\async expects", 0);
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

    SSI@asyncSite[(ret >>> 2) & (SSI_ASYNC_SITES - 1)][E_ASYNC_TASK_SITE_RETURN]  = ret;
    SSI@asyncSite[(ret >>> 2) & (SSI_ASYNC_SITES - 1)][E_ASYNC_TASK_SITE_ADDRESS] = SSI_AsyncStoreInternal(ret);

    __emit(jump await_known);

await_full:
    return SSI_AsyncFailInternal("MAX_ASYNC_TASK_WAITS functions are waiting already", MAX_ASYNC_TASK_WAITS);
}

stock bool:AsyncTask_SetResultArray(AsyncTask:asyncTask, const SSI_TAGS:result[], size = sizeof (result)) {
    new const
        AsyncTaskSlot:slot = SSI_AsyncSlotInternal(asyncTask)
    ;

    if (slot == INVALID_ASYNC_TASK_SLOT) {
        return false;
    }

    if (SSI@asyncTask[slot][E_ASYNC_TASK_DONE]) {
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
    SSI@asyncTask[slot][E_ASYNC_TASK_ARRAY_SIZE] = size;
    SSI@asyncTask[slot][E_ASYNC_TASK_STRING]     = false;

    return AsyncTask_SetResult(asyncTask, SSI@asyncArray[block][0]);
}

stock bool:AsyncTask_SetResultString(AsyncTask:asyncTask, const result[]) {
    new const
        AsyncTaskSlot:slot = SSI_AsyncSlotInternal(asyncTask),
        length = strlen(result)
    ;

    if (slot == INVALID_ASYNC_TASK_SLOT) {
        return false;
    }

    if (SSI@asyncTask[slot][E_ASYNC_TASK_DONE]) {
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
    SSI@asyncTask[slot][E_ASYNC_TASK_ARRAY_SIZE] = length + 1;
    SSI@asyncTask[slot][E_ASYNC_TASK_STRING]     = true;

    return AsyncTask_SetResult(asyncTask, SSI@asyncArray[block][0]);
}

stock AsyncTask_GetResultArray(AsyncTask:asyncTask, SSI_TAGS:output[], size = sizeof (output)) {
    new const
        AsyncTaskSlot:slot = SSI_AsyncSlotInternal(asyncTask)
    ;

    if (slot == INVALID_ASYNC_TASK_SLOT) {
        return 0;
    }

    if (!SSI@asyncTask[slot][E_ASYNC_TASK_DONE]) {
        return 0;
    }

    if (SSI@asyncTask[slot][E_ASYNC_TASK_ARRAY] == 0) {
        return 0;
    }

    new const
        address = __emit(load.s.pri output)
    ;

    return SSI_AsyncFillInternal(slot, address, size);
}

stock AsyncTask_GetResultString(AsyncTask:asyncTask, output[], size = sizeof (output)) {
    return AsyncTask_GetResultArray(asyncTask, output, size);
}

stock AsyncTask_Yield(SSI_TAGS:value) {
    SSI@asyncYield = value;
}

stock AsyncTask:SSI@Async_Output(AsyncTask:asyncTask, SSI_TAGS:output[], size) {
    if (SSI_AsyncSlotInternal(asyncTask) != INVALID_ASYNC_TASK_SLOT) {
        SSI@asyncOutputTask = asyncTask;
        SSI@asyncOutput     = __emit(load.s.pri output);
        SSI@asyncOutputSize = size;
    }

    return asyncTask;
}

stock AsyncTask:SSI@Async_Return(AsyncTask:self, value) {
    new const
        AsyncTask:asyncTask = (self == SSI_ASYNC_FRESH) ? AsyncTask_New(true) : self
    ;

    AsyncTask_SetResult(asyncTask, value);

    return asyncTask;
}

stock AsyncTask:SSI@Async_ReturnString(AsyncTask:self, const value[]) {
    new const
        AsyncTask:asyncTask = (self == SSI_ASYNC_FRESH) ? AsyncTask_New(true) : self
    ;

    if (!AsyncTask_SetResultString(asyncTask, value)) {
        AsyncTask_SetResult(asyncTask, 0);
    }

    return asyncTask;
}

stock AsyncTask:SSI@Async_ReturnArray(AsyncTask:self, const SSI_TAGS:value[], size = sizeof (value)) {
    new const
        AsyncTask:asyncTask = (self == SSI_ASYNC_FRESH) ? AsyncTask_New(true) : self
    ;

    if (!AsyncTask_SetResultArray(asyncTask, value, size)) {
        AsyncTask_SetResult(asyncTask, 0);
    }

    return asyncTask;
}

stock SSI@Async_End(AsyncTask:self) {
    new const
        AsyncTask:asyncTask = SSI@Async_Return(self, 0),
        outer               = __emit(load.s.pri 0)
    ;

    __emit(
        load.s.alt asyncTask,
        load.s.pri outer,
        sctrl 4,
        move.pri,
        retn
    );

    return 0;
}

stock bool:AsyncTask_Keep(AsyncTask:asyncTask) {
    new const
        AsyncTaskSlot:slot = SSI_AsyncSlotInternal(asyncTask)
    ;

    if (slot == INVALID_ASYNC_TASK_SLOT) {
        return false;
    }

    SSI@asyncTask[slot][E_ASYNC_TASK_ONCE] = false;
    SSI@asyncTask[slot][E_ASYNC_TASK_HELD] = 0;

    if (SSI@asyncTask[slot][E_ASYNC_TASK_LOOSE]) {
        SSI@asyncTask[slot][E_ASYNC_TASK_LOOSE] = false;
        Collection_Remove(AsyncTaskLoose, slot);
    }

    return true;
}

stock AsyncTask:SSI@Async_Own(owner, tag, AsyncTask:asyncTask) {
    new const
        AsyncTaskSlot:slot = SSI_AsyncSlotInternal(asyncTask)
    ;

    if (slot == INVALID_ASYNC_TASK_SLOT) {
        return asyncTask;
    }

    if (SSI@asyncTask[slot][E_ASYNC_TASK_OWNED]) {
        SSI_AsyncUnownInternal(slot);
    }

    new const
        group = (owner ^ tag) & (SSI_ASYNC_OWNER_GROUPS - 1),
        head  = SSI@asyncOwnerHead[group]
    ;

    SSI@asyncTask[slot][E_ASYNC_TASK_OWNED]      = true;
    SSI@asyncTask[slot][E_ASYNC_TASK_OWNER]      = owner;
    SSI@asyncTask[slot][E_ASYNC_TASK_OWNER_TAG]  = tag;
    SSI@asyncTask[slot][E_ASYNC_TASK_OWNER_PREV] = 0;
    SSI@asyncTask[slot][E_ASYNC_TASK_OWNER_NEXT] = head;

    if (head != 0) {
        SSI@asyncTask[AsyncTaskSlot:(head - 1)][E_ASYNC_TASK_OWNER_PREV] = _:slot + 1;
    }

    SSI@asyncOwnerHead[group] = _:slot + 1;

    return asyncTask;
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
            AsyncTaskSlot:slot = AsyncTaskSlot:(at - 1)
        ;

        next = SSI@asyncTask[slot][E_ASYNC_TASK_OWNER_NEXT];

        if (SSI@asyncTask[slot][E_ASYNC_TASK_OWNER] != owner) {
            continue;
        }

        if (SSI@asyncTask[slot][E_ASYNC_TASK_OWNER_TAG] != tag) {
            continue;
        }

        ++freed;

        if (SSI@asyncTask[slot][E_ASYNC_TASK_OWNED]) {
            SSI_AsyncFreeInternal(slot);
        }
    }

    return freed;
}

stock AsyncTask:AsyncTask_All(AsyncTask:...) {
    return SSI_AsyncJoinInternal(false, __emit(lctrl 5));
}

stock AsyncTask:AsyncTask_Any(AsyncTask:...) {
    return SSI_AsyncJoinInternal(true, __emit(lctrl 5));
}

stock bool:AsyncTask_IsValid(AsyncTask:asyncTask) {
    return SSI_AsyncSlotInternal(asyncTask) != INVALID_ASYNC_TASK_SLOT;
}

stock bool:AsyncTask_IsDone(AsyncTask:asyncTask) {
    new const
        AsyncTaskSlot:slot = SSI_AsyncSlotInternal(asyncTask)
    ;

    if (slot == INVALID_ASYNC_TASK_SLOT) {
        return false;
    }

    return SSI@asyncTask[slot][E_ASYNC_TASK_DONE];
}

stock AsyncTask_Result(AsyncTask:asyncTask) {
    new const
        AsyncTaskSlot:slot = SSI_AsyncSlotInternal(asyncTask)
    ;

    if (slot == INVALID_ASYNC_TASK_SLOT) {
        return 0;
    }

    if (!SSI@asyncTask[slot][E_ASYNC_TASK_DONE]) {
        return 0;
    }

    return SSI@asyncTask[slot][E_ASYNC_TASK_RESULT];
}

stock bool:AsyncTask_Delete(AsyncTask:asyncTask) {
    new const
        AsyncTaskSlot:slot = SSI_AsyncSlotInternal(asyncTask)
    ;

    if (slot == INVALID_ASYNC_TASK_SLOT) {
        return false;
    }

    SSI_AsyncFreeInternal(slot);

    return true;
}

stock AsyncTask_Count() {
    return SSI@asyncTaskHigh - SSI@asyncFreeCount;
}

stock AsyncTask_Waiting() {
    return SSI@asyncWaitHigh - SSI@asyncWaitFreeCount;
}

/**
 * # Calls
 */

public @SSI_AsyncSweep() {
    SSI@asyncSweeping = false;

    while (Collection_Count(AsyncTaskLoose) != 0) {
        new
            AsyncTaskSlot:slot = INVALID_ASYNC_TASK_SLOT
        ;

        foreach (new AsyncTaskSlot:loose : AsyncTaskLoose) {
            slot = loose;
            break;
        }

        SSI_AsyncFreeInternal(slot);
    }

    return 1;
}

hook OnPlayerConnect@Async(playerid) {
    AsyncTask_FreeOwned(playerid);

    return 1;
}

hook OnPlayerDisconnect@Async(playerid, reason) {
    AsyncTask_FreeOwned(playerid);

    return 1;
}

hook native bool:DestroyVehicle@Async(vehicleid) {
    AsyncTask_FreeOwned(Vehicle:vehicleid);

    return bool:DestroyVehicle(vehicleid);
}

hook native bool:DestroyObject@Async(objectid) {
    AsyncTask_FreeOwned(Object:objectid);

    return bool:DestroyObject(objectid);
}

hook native bool:DestroyPickup@Async(pickup) {
    AsyncTask_FreeOwned(Pickup:pickup);

    return bool:DestroyPickup(pickup);
}

#if defined _streamer_included && defined STREAMER_ENABLE_TAGS
    hook native DestroyDynamicObject@Async(STREAMER_TAG_OBJECT:objectid) {
        AsyncTask_FreeOwned(objectid);

        return DestroyDynamicObject(objectid);
    }

    hook native DestroyDynamicPickup@Async(STREAMER_TAG_PICKUP:pickupid) {
        AsyncTask_FreeOwned(pickupid);

        return DestroyDynamicPickup(pickupid);
    }

    hook native DestroyDynamicCP@Async(STREAMER_TAG_CP:checkpointid) {
        AsyncTask_FreeOwned(checkpointid);

        return DestroyDynamicCP(checkpointid);
    }

    hook native DestroyDynamicRaceCP@Async(STREAMER_TAG_RACE_CP:checkpointid) {
        AsyncTask_FreeOwned(checkpointid);

        return DestroyDynamicRaceCP(checkpointid);
    }

    hook native DestroyDynamicMapIcon@Async(STREAMER_TAG_MAP_ICON:iconid) {
        AsyncTask_FreeOwned(iconid);

        return DestroyDynamicMapIcon(iconid);
    }

    hook native DestroyDynamic3DTextLabel@Async(STREAMER_TAG_3D_TEXT_LABEL:id) {
        AsyncTask_FreeOwned(id);

        return DestroyDynamic3DTextLabel(id);
    }

    hook native DestroyDynamicArea@Async(STREAMER_TAG_AREA:areaid) {
        AsyncTask_FreeOwned(areaid);

        return DestroyDynamicArea(areaid);
    }

    hook native DestroyDynamicActor@Async(STREAMER_TAG_ACTOR:actorid) {
        AsyncTask_FreeOwned(actorid);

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
