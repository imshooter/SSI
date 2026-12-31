#if defined _INC_SSI_ASYNC
    #endinput
#endif
#define _INC_SSI_ASYNC

#include <open.mp>
#include <SSI\amx>
#include <SSI\collection>
#include <SSI\hooks>

/**
 * Tasks, as in PawnPlus but without a plugin: values that arrive later, and
 * functions that wait for them in the middle of their code:
 *
 *     Countdown(playerid) {
 *         for (new i = 3; i != 0; --i) {
 *             GameTextForPlayer(playerid, "%i", 1000, 4, i);
 *             await<playerid> Task_Ms(1000);
 *         }
 *
 *         GameTextForPlayer(playerid, "Go!", 1000, 4);
 *     }
 *
 * - `await` gives the result of a task. While the task has none, the function
 *   is saved with its arguments and locals and returns, so its caller and the
 *   server go on. When the result comes, it goes on from the `await`.
 * - `SSI_Extra\async-dialog` and `SSI_Extra\async-mysql` give tasks for
 *   dialogs and queries, and `Task_Ms` one for some time. `Task_New` makes one
 *   that your code finishes with `Task_SetResult`.
 * - A function declared `async` is waited for too. It gives its caller a task,
 *   and `return async` gives that task its result:
 *
 *         async Task:LoadMoney(accountid) {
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
 *   given to `Task_Yield` before the `await`.
 * - `await<owner>` gives the task an owner, as `EBC` gives one to an inline:
 *   when the player leaves or the vehicle is destroyed, the function never goes
 *   on. The owner is written without spaces, and `Task_Own` gives one to a task
 *   waited for later.
 * - `await_str(name)` and `await_arr(cells)` fill a local or a global with the
 *   string or the array of a task, which gets it from `Task_SetResultString`,
 *   `Task_SetResultArray`, `return async_string` or `return async_array`:
 *
 *         new
 *             name[MAX_PLAYER_NAME + 1]
 *         ;
 *
 *         await_str(name) FetchCharacterName(characterid);
 *
 * - `Task_All` waits for several tasks at the same time, and `Task_Any` for
 *   the first of them, as a timeout:
 *
 *         await Task_All(LoadHouses(), LoadVehicles(), LoadBusinesses());
 *
 * - A task made once, as those of `async` functions, is deleted when its result
 *   is taken, or at the end of the server tick when nobody takes it.
 *   `Task_Keep` keeps one.
 *
 * What to watch for:
 *
 * - Arguments passed by reference, and arrays passed as arguments, are memory
 *   of the caller, which is gone after an `await`. Copy them to a local first.
 * - `await` goes in a declaration, an assignment, a condition, a `return` or
 *   the last argument of a call. With arguments after it, as in
 *   `Foo(await F(), text)`, or in a function with `...`, it stops the callback
 *   with an error: put it in a variable first.
 * - `await` takes a call, and `Task_Await` a task in a variable. A string with
 *   a quote or a bracket and no pair, as `"it's"`, does not compile in the call
 *   of an `await`: put it in a variable first, or the call in `Task_Await`.
 * - A function holds at most `SSI_ASYNC_CELLS` cells of arguments and locals
 *   while it waits.
 */

/**
 * # Header
 */

#if !defined MAX_TASKS
    #define MAX_TASKS (TaskRecord:1024)
#endif

#if !defined MAX_TASK_WAITS
    #define MAX_TASK_WAITS (256)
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
 * Links from tasks to the `Task_All` and `Task_Any` that wait for them.
 */
#if !defined SSI_ASYNC_LINKS
    #define SSI_ASYNC_LINKS (256)
#endif

#define INVALID_TASK (Task:-1)
#define INVALID_TASK_RECORD (TaskRecord:-1)

/**
 * The first local of an async function until its first `await`. That `await`
 * puts the task of the call in its place.
 */
#define SSI_ASYNC_FRESH (Task:-0x5A5C17A5)

/**
 * The ticket of a record holds its slot plus `MAX_TASKS` times a generation
 * from `1`, and the negative of the last ticket while the record is free. The
 * waits of a task and the tasks of an owner group are lists, each one plus `1`
 * so that `0` is none, and a free record keeps every field but the ticket as a
 * new task needs it.
 */
static enum E_TASK_DATA {
    E_TASK_TICKET,
    E_TASK_RESULT,
    bool:E_TASK_DONE,
    bool:E_TASK_ONCE,
    bool:E_TASK_LOOSE,
    bool:E_TASK_OWNED,
    E_TASK_FIRST,
    E_TASK_LAST,
    E_TASK_OWNER,
    E_TASK_OWNER_TAG,
    E_TASK_OWNER_PREV,
    E_TASK_OWNER_NEXT,
    E_TASK_ARRAY,
    E_TASK_ARRAY_SIZE,
    bool:E_TASK_STRING,
    E_TASK_LINKS,
    E_TASK_REMAINING,
    E_TASK_HELD,
    bool:E_TASK_ANY
};

static enum E_TASK_WAIT_DATA {
    E_TASK_WAIT_NEXT,
    E_TASK_WAIT_RETURN,
    E_TASK_WAIT_LOCALS,
    E_TASK_WAIT_ARGS,
    E_TASK_WAIT_BELOW,
    E_TASK_WAIT_ADDRESS,
    E_TASK_WAIT_OUTPUT,
    E_TASK_WAIT_OUTPUT_SIZE,
    bool:E_TASK_WAIT_IN_FRAME
};

/**
 * A link of a task to the `Task_All` or `Task_Any` waiting for it, or of a
 * `Task_All` to a task done that it holds.
 */
static enum E_TASK_LINK_DATA {
    E_TASK_LINK_NEXT,
    Task:E_TASK_LINK_TARGET,
    E_TASK_LINK_INDEX,
    bool:E_TASK_LINK_HOLD
};

static enum E_TASK_SITE_DATA {
    E_TASK_SITE_RETURN,
    E_TASK_SITE_ADDRESS
};

static stock
    SSI@asyncTask[MAX_TASKS][E_TASK_DATA],
    SSI@asyncWait[MAX_TASK_WAITS][E_TASK_WAIT_DATA],
    SSI@asyncImage[MAX_TASK_WAITS][SSI_ASYNC_CELLS],
    SSI@asyncSite[SSI_ASYNC_SITES][E_TASK_SITE_DATA],
    SSI@asyncArray[SSI_ASYNC_ARRAYS][SSI_ASYNC_ARRAY_CELLS],
    SSI@asyncArrayFree[SSI_ASYNC_ARRAYS],
    SSI@asyncLink[SSI_ASYNC_LINKS][E_TASK_LINK_DATA],
    SSI@asyncLinkFree[SSI_ASYNC_LINKS],
    TaskRecord:SSI@asyncFree[_:MAX_TASKS],
    SSI@asyncWaitFree[MAX_TASK_WAITS],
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
    Collection:TaskLoose<MAX_TASKS>
;

#define TaskLoose:SSI@tag TaskRecord:

/**
 * Byte offsets and limits for the assembly of `Task_New`, `Task_SetResult`,
 * `Task_Await` and the resume. A record row is found through the first
 * dimension of its array, the ticket, the next wait and the return of a site
 * are the first cell of their row.
 */
static enum {
    SSI_ASYNC_TASKS           = _:MAX_TASKS,
    SSI_ASYNC_WAITS           = MAX_TASK_WAITS,
    SSI_ASYNC_TICKET_LIMIT    = cellmax - _:MAX_TASKS,
    SSI_ASYNC_SPAN_MAX        = SSI_ASYNC_CELLS * 4,
    SSI_ASYNC_SITE_MASK       = SSI_ASYNC_SITES - 1,
    SSI_ASYNC_FRESH_CELL      = _:SSI_ASYNC_FRESH,
    SSI_ASYNC_RESULT_AT       = _:E_TASK_RESULT * 4,
    SSI_ASYNC_DONE_AT         = _:E_TASK_DONE * 4,
    SSI_ASYNC_ONCE_AT         = _:E_TASK_ONCE * 4,
    SSI_ASYNC_OWNED_AT        = _:E_TASK_OWNED * 4,
    SSI_ASYNC_FIRST_AT        = _:E_TASK_FIRST * 4,
    SSI_ASYNC_LAST_AT         = _:E_TASK_LAST * 4,
    SSI_ASYNC_ARRAY_AT        = _:E_TASK_ARRAY * 4,
    SSI_ASYNC_LINKS_AT        = _:E_TASK_LINKS * 4,
    SSI_ASYNC_RETURN_AT       = _:E_TASK_WAIT_RETURN * 4,
    SSI_ASYNC_LOCALS_AT       = _:E_TASK_WAIT_LOCALS * 4,
    SSI_ASYNC_ARGS_AT         = _:E_TASK_WAIT_ARGS * 4,
    SSI_ASYNC_BELOW_AT        = _:E_TASK_WAIT_BELOW * 4,
    SSI_ASYNC_ADDRESS_AT      = _:E_TASK_WAIT_ADDRESS * 4,
    SSI_ASYNC_OUTPUT_SIZE_AT  = _:E_TASK_WAIT_OUTPUT_SIZE * 4,
    SSI_ASYNC_SITE_ADDRESS_AT = _:E_TASK_SITE_ADDRESS * 4
};

/**
 * The opcodes read in the code after an `await`, as `amx.h` numbers them.
 */
static enum {
    SSI_ASYNC_OP_CONST_PRI = 11,
    SSI_ASYNC_OP_STOR_I    = 23,
    SSI_ASYNC_OP_STRB_I    = 24,
    SSI_ASYNC_OP_MOVE_PRI  = 33,
    SSI_ASYNC_OP_MOVE_ALT  = 34,
    SSI_ASYNC_OP_XCHG      = 35,
    SSI_ASYNC_OP_PUSH_PRI  = 36,
    SSI_ASYNC_OP_PUSH_C    = 39,
    SSI_ASYNC_OP_PUSH      = 40,
    SSI_ASYNC_OP_PUSH_S    = 41,
    SSI_ASYNC_OP_POP_PRI   = 42,
    SSI_ASYNC_OP_POP_ALT   = 43,
    SSI_ASYNC_OP_HEAP      = 45,
    SSI_ASYNC_OP_CALL      = 49,
    SSI_ASYNC_OP_SHL       = 65,
    SSI_ASYNC_OP_SHR       = 66,
    SSI_ASYNC_OP_SSHR      = 67,
    SSI_ASYNC_OP_SHL_C_PRI = 68,
    SSI_ASYNC_OP_SHR_C_PRI = 70,
    SSI_ASYNC_OP_SMUL      = 72,
    SSI_ASYNC_OP_UMUL      = 75,
    SSI_ASYNC_OP_ADD       = 78,
    SSI_ASYNC_OP_SUB       = 79,
    SSI_ASYNC_OP_SUB_ALT   = 80,
    SSI_ASYNC_OP_AND       = 81,
    SSI_ASYNC_OP_OR        = 82,
    SSI_ASYNC_OP_XOR       = 83,
    SSI_ASYNC_OP_NOT       = 84,
    SSI_ASYNC_OP_NEG       = 85,
    SSI_ASYNC_OP_INVERT    = 86,
    SSI_ASYNC_OP_ADD_C     = 87,
    SSI_ASYNC_OP_SMUL_C    = 88,
    SSI_ASYNC_OP_ZERO_PRI  = 89,
    SSI_ASYNC_OP_EQ        = 95,
    SSI_ASYNC_OP_NEQ       = 96,
    SSI_ASYNC_OP_SLESS     = 101,
    SSI_ASYNC_OP_SLEQ      = 102,
    SSI_ASYNC_OP_SGRTR     = 103,
    SSI_ASYNC_OP_SGEQ      = 104,
    SSI_ASYNC_OP_EQ_C_PRI  = 105,
    SSI_ASYNC_OP_INC_PRI   = 107,
    SSI_ASYNC_OP_DEC_PRI   = 112,
    SSI_ASYNC_OP_MOVS      = 117,
    SSI_ASYNC_OP_SYSREQ_C  = 123,
    SSI_ASYNC_OP_PUSH_ADR  = 133,
    SSI_ASYNC_OP_SYSREQ_N  = 135
};

#assert _:E_TASK_TICKET == 0
#assert _:E_TASK_WAIT_NEXT == 0
#assert _:E_TASK_SITE_RETURN == 0

static stock
    bool:SSI@asyncSweeping,
    SSI@asyncYield,
    SSI@asyncPatchSave,
    SSI@asyncPatchResume,
    SSI@asyncJumpReturn,
    SSI@asyncJumpLocals,
    SSI@asyncJumpResult,
    Task:SSI@asyncOutputTask,
    SSI@asyncOutput,
    SSI@asyncOutputSize,
    TaskRecord:SSI@asyncResumeRecord
;

/**
 * # Functions
 */

/**
 * @brief      Make a task, not done yet.
 *
 * A task made once is deleted when a function takes its result: the functions
 * waiting for it when it gets the result, or the first `await` after.
 *
 * @param      once  Whether it is deleted once its result is taken.
 *
 * @return     - the task
 *             - `INVALID_TASK` when `MAX_TASKS` exist
 */
forward Task:Task_New(bool:once = false);

/**
 * @brief      Declare a function that gives a task: the task of the call at its
 *             first `await`, or a task done already when it returns first.
 *
 *     async Task:LoadMoney(playerid) {
 *         return async 0;
 *     }
 *
 * The end of the function gives the task the result `0`.
 */
#define async%9\32;%0(%1) %0(%1) for (new Task:SSI@self = SSI_ASYNC_FRESH; ; SSI@Async_End(SSI@self))

/**
 * @brief      Give the task of an async function its result, and return.
 *             `async_string` gives it a string and `async_array` an array, as
 *             `Task_SetResultString` and `Task_SetResultArray` do.
 *
 *     return async money;
 *     return async_string name;
 */
#define return%8\32;async%9\32;%0; return SSI@AsyncReturn%9_(SSI@self,%0);
#define SSI@AsyncReturn_(%0,%1) SSI@Async_Return(%0,_:(%1))
#define SSI@AsyncReturn_string_(%0,%1) SSI@Async_ReturnString(%0,%1)
#define SSI@AsyncReturn_array_(%0,%1) SSI@Async_ReturnArray(%0,%1)

/**
 * @brief      Give a task its result, and go on with every function waiting
 *             for it, in the order they started waiting.
 *
 * @param      task    The task.
 * @param      result  Its result.
 *
 * @return     - `true` the task is done
 *             - `false` it is not a task, or it was done already
 */
forward bool:Task_SetResult(Task:task, {_, bool, Float}:result);

/**
 * @brief      Give a task an array as its result, and go on with every function
 *             waiting for it. The result in a cell is its first cell, as in
 *             PawnPlus.
 *
 * @param      task    The task.
 * @param      result  The array, of at most `SSI_ASYNC_ARRAY_CELLS` cells.
 * @param      size    Cells of `result`.
 *
 * @return     - `true` the task is done
 *             - `false` it is not a task, it was done already, the array is too
 *               long or `SSI_ASYNC_ARRAYS` are kept
 */
forward bool:Task_SetResultArray(Task:task, const {_, bool, Float}:result[], size = sizeof (result));

/**
 * @brief      Give a task a string as its result, and go on with every function
 *             waiting for it. The result in a cell is its first character,
 *             as in PawnPlus.
 *
 * @param      task    The task.
 * @param      result  The string, packed or not, shorter than
 *                     `SSI_ASYNC_ARRAY_CELLS`.
 *
 * @return     - `true` the task is done
 *             - `false` it is not a task, it was done already, the string is
 *               too long or `SSI_ASYNC_ARRAYS` are kept
 */
forward bool:Task_SetResultString(Task:task, const result[]);

/**
 * @brief      The string or the array a task that is done has as its result. A
 *             string is cut to fit and ends in `EOS`.
 *
 * @param      task    The task.
 * @param      output  Array for it.
 * @param      size    Size of `output`.
 *
 * @return     - the length of the string or the cells of the array written
 *             - `0` it is not done, or has neither
 */
forward Task_GetResultArray(Task:task, {_, bool, Float}:output[], size = sizeof (output));

/**
 * @brief      `Task_GetResultArray` for a string, as PawnPlus has both.
 *
 * @param      task    The task.
 * @param      output  Array for it.
 * @param      size    Size of `output`.
 *
 * @return     - the length of the string or the cells of the array written
 *             - `0` it is not done, or has neither
 */
forward Task_GetResultString(Task:task, output[], size = sizeof (output));

/**
 * @brief      Wait for a task in the function this is written in.
 *
 * A task that is done gives its result at once. Otherwise the function is
 * saved and returns, and goes on from here once the task has its result.
 * Waiting for something that is not a task, as `INVALID_TASK` when `MAX_TASKS`
 * exist, stops the callback with an error, as the other refusals do.
 *
 * @param      task  The task.
 *
 * @return     - the result of the task
 */
forward Task_Await(Task:task);

/**
 * @brief      Wait for the task of a call in the function this is written in,
 *             with an owner between angle brackets or none.
 *
 *     new const
 *         money = await LoadMoney(accountid)
 *     ;
 *
 *     await<playerid> Task_Ms(500);
 *
 * It is `Task_Await` of the call, with `Task_Own` when there is an owner.
 */
#define await%9\32;%0(%1) Task_Await(SSI@AwaitOwner%9_(%0(%1)))
#define SSI@AwaitOwner_(%0) %0
#define SSI@AwaitOwner<%0>_(%1) Task_Own(%0,%1)

/**
 * @brief      `await` that also fills an array with the string or the array the
 *             task gets when the function goes on, as in PawnPlus.
 *
 *     new
 *         name[MAX_PLAYER_NAME + 1]
 *     ;
 *
 *     await_str(name) FetchCharacterName(characterid);
 *     await_arr(scores)<playerid> FetchScores(playerid);
 *
 * The array is a local of the function that waits or a global, and an owner
 * goes after it as for `await`. The task knows whether it got a string, cut
 * to fit and ended in `EOS`, or cells, so `await_str` and `await_arr` do the
 * same. The `await` gives the result in a cell, the first cell of the array
 * or the first character of the string, as `task_await` does in PawnPlus.
 */
#define await_arr(%0)%9\32;%1(%2) Task_AwaitArray(SSI@AwaitOwner%9_(%1(%2)),%0)
#define await_str(%0)%9\32;%1(%2) Task_AwaitString(SSI@AwaitOwner%9_(%1(%2)),%0)

/**
 * @brief      `Task_Await` that fills an array with the string or the array the
 *             task gets.
 *
 * @param      task    The task.
 * @param      output  A local of the function that waits, or a global.
 *
 * @return     - the result of the task
 */
forward Task_AwaitArray(Task:task, {_, bool, Float}:output[]);
#define Task_AwaitArray(%0,%1) Task_Await(SSI@Async_Output(%0,%1,sizeof(%1)))

/**
 * @brief      `Task_AwaitArray` for a string, as PawnPlus has both.
 *
 * @param      task    The task.
 * @param      output  A local of the function that waits, or a global.
 *
 * @return     - the result of the task
 */
forward Task_AwaitString(Task:task, output[]);
#define Task_AwaitString(%0,%1) Task_Await(SSI@Async_Output(%0,%1,sizeof(%1)))

/**
 * @brief      Set what the next `await` returns to the caller of its function
 *             when it waits. An async function gives its task instead.
 *
 * @param      value  The value, `0` when this is not called.
 */
forward Task_Yield({_, bool, Float}:value);

/**
 * @brief      Keep a task made once, so it stays until `Task_Delete`.
 *
 * @param      task  The task.
 *
 * @return     - `true` it is kept
 *             - `false` it is not a task
 */
forward bool:Task_Keep(Task:task);

/**
 * @brief      Give a task an owner: the task is deleted, and the functions
 *             waiting for it never go on, when the owner goes.
 *
 * The tag of the owner tells what it is. Without one it is a player, gone when
 * they leave. `Vehicle:`, `Object:` and `Pickup:` go with `DestroyVehicle`,
 * `DestroyObject` and `DestroyPickup`. With the streamer included before this
 * file and `STREAMER_ENABLE_TAGS`, its items are owners too: `DynamicObject:`,
 * `DynamicArea:` and the rest go with their `DestroyDynamic*`,
 * `DestroyAllDynamic*` and `Streamer_DestroyAllItems`. A library with a tag of
 * its own calls `Task_FreeOwned` when it destroys one.
 *
 * @param      owner  The owner, as `EBC` takes it.
 * @param      task   The task.
 *
 * @return     - the task
 */
forward Task:Task_Own(owner, Task:task);
#define Task_Own(%0,%1) SSI@Async_Own(_:(%0),tagof(%0),%1)
#define SSI@Async_Own(_:(%0:%1),%2,%3) SSI@Async_Own(_:%0:(%1),tagof(%0:),%3)

/**
 * @brief      Delete every task of an owner, as when it is destroyed. A library
 *             calls it for the owners of its own tag.
 *
 * @param      owner  The owner, as `Task_Own` takes it.
 *
 * @return     - how many were deleted
 */
forward Task_FreeOwned(owner);
#define Task_FreeOwned(%0) SSI@Async_FreeOwned(_:(%0),tagof(%0))
#define SSI@Async_FreeOwned(_:(%0:%1),%2) SSI@Async_FreeOwned(_:%0:(%1),tagof(%0:))

/**
 * @brief      Make a task, made once, that gets the result `0` after some
 *             time.
 *
 * @param      interval  Milliseconds.
 *
 * @return     - the task
 *             - `INVALID_TASK` when `MAX_TASKS` exist
 */
forward Task:Task_Ms(interval);

/**
 * @brief      Wait some time in the function this is written in.
 *
 * @param      interval  Milliseconds.
 */
forward Task_Wait(interval);
#define Task_Wait(%0) Task_Await(Task_Ms(%0))

/**
 * @brief      A task that gets its result when every task given has one, so
 *             several run at the same time and a function goes on after all.
 *
 *     await Task_All(LoadRanks(), LoadMembers(), LoadBanks());
 *
 * The `Task_All` holds the tasks made once that are done, so each result is
 * read with `Task_Result` after the `await` until the function waits again.
 * A task deleted before it gets a result deletes the `Task_All` too, so the
 * functions waiting for it never go on, as for the task. A value that is not
 * a task fails as for `Task_Await`.
 *
 * @param      ...  The tasks.
 *
 * @return     - the task, made once, that gets `0`
 *             - `INVALID_TASK` when `MAX_TASKS` exist
 */
forward Task:Task_All(Task:...);

/**
 * @brief      A task that gets its result when the first of the tasks given
 *             has one: the place of that task among them, from `0`.
 *
 *     switch (await Task_Any(Dialog_ShowInputAsync(playerid, "Code", "Write it:", "OK"), Task_Ms(30000))) {
 *         case 0: {
 *             // answered
 *         }
 *         case 1: {
 *             // thirty seconds went by
 *         }
 *     }
 *
 * Results stay readable as for `Task_All`, and a task done already ends it
 * at once. The `Task_Any` is deleted when every task given is.
 *
 * @param      ...  The tasks.
 *
 * @return     - the task, made once, that gets the place of the first task
 *               done, `-1` when none was given
 *             - `INVALID_TASK` when `MAX_TASKS` exist
 */
forward Task:Task_Any(Task:...);

/**
 * @brief      Whether a task exists.
 *
 * @param      task  The task.
 */
forward bool:Task_IsValid(Task:task);

/**
 * @brief      Whether a task has its result.
 *
 * @param      task  The task.
 */
forward bool:Task_IsDone(Task:task);

/**
 * @brief      The result of a task that is done.
 *
 * @param      task  The task.
 *
 * @return     - the result
 *             - `0` when it is not done, or not a task
 */
forward Task_Result(Task:task);

/**
 * @brief      Delete a task. The functions waiting for it never go on.
 *
 * @param      task  The task.
 *
 * @return     - `true` it was deleted
 *             - `false` it is not a task
 */
forward bool:Task_Delete(Task:task);

/**
 * @brief      How many tasks exist.
 */
forward Task_Count();

/**
 * @brief      How many functions are waiting for a task.
 */
forward Task_Waiting();

/**
 * # Internal
 */

forward @SSI_AsyncTimer(Task:task);
forward @SSI_AsyncSweep();

static stock TaskRecord:SSI_AsyncRecordInternal(Task:task) {
    if (_:task < _:MAX_TASKS) {
        return INVALID_TASK_RECORD;
    }

    new const
        TaskRecord:record = TaskRecord:(_:task % _:MAX_TASKS)
    ;

    if (SSI@asyncTask[record][E_TASK_TICKET] != _:task) {
        return INVALID_TASK_RECORD;
    }

    return record;
}

static stock SSI_AsyncUnownInternal(TaskRecord:record) {
    new const
        prev = SSI@asyncTask[record][E_TASK_OWNER_PREV],
        next = SSI@asyncTask[record][E_TASK_OWNER_NEXT]
    ;

    if (prev == 0) {
        SSI@asyncOwnerHead[(SSI@asyncTask[record][E_TASK_OWNER] ^ SSI@asyncTask[record][E_TASK_OWNER_TAG]) & (SSI_ASYNC_OWNER_GROUPS - 1)] = next;
    } else {
        SSI@asyncTask[TaskRecord:(prev - 1)][E_TASK_OWNER_NEXT] = next;
    }

    if (next != 0) {
        SSI@asyncTask[TaskRecord:(next - 1)][E_TASK_OWNER_PREV] = prev;
    }

    SSI@asyncTask[record][E_TASK_OWNED] = false;
}

static stock SSI_AsyncFreeInternal(TaskRecord:record) {
    if (SSI@asyncTask[record][E_TASK_OWNED]) {
        SSI_AsyncUnownInternal(record);
    }

    if (SSI@asyncTask[record][E_TASK_LOOSE]) {
        SSI@asyncTask[record][E_TASK_LOOSE] = false;
        Collection_Remove(TaskLoose, record);
    }

    if (SSI@asyncTask[record][E_TASK_FIRST] != 0) {
        for (new next = SSI@asyncTask[record][E_TASK_FIRST]; next != 0; next = SSI@asyncWait[next - 1][E_TASK_WAIT_NEXT]) {
            SSI@asyncWait[next - 1][E_TASK_WAIT_OUTPUT_SIZE] = 0;
            SSI@asyncWaitFree[SSI@asyncWaitFreeCount++] = next - 1;
        }

        SSI@asyncTask[record][E_TASK_FIRST] = 0;
        SSI@asyncTask[record][E_TASK_LAST]  = 0;
    }

    if (SSI@asyncTask[record][E_TASK_ARRAY] != 0) {
        SSI@asyncArrayFree[SSI@asyncArrayFreeCount++] = SSI@asyncTask[record][E_TASK_ARRAY] - 1;
        SSI@asyncTask[record][E_TASK_ARRAY] = 0;
    }

    SSI@asyncTask[record][E_TASK_TICKET] = -SSI@asyncTask[record][E_TASK_TICKET];
    SSI@asyncTask[record][E_TASK_HELD]   = 0;
    SSI@asyncFree[SSI@asyncFreeCount++] = record;

    if (SSI@asyncTask[record][E_TASK_LINKS] != 0) {
        SSI_AsyncLinksInternal(record, false);
    }
}

static stock SSI_AsyncLooseInternal(TaskRecord:record) {
    SSI@asyncTask[record][E_TASK_LOOSE] = true;
    Collection_Add(TaskLoose, record);

    if (!SSI@asyncSweeping) {
        SSI@asyncSweeping = true;
        SetTimer("@SSI_AsyncSweep", 0, false);
    }
}

/**
 * A `Task_All` still waiting holds the tasks made once that are done as kept
 * ones. The last to let one go makes it loose, never made once again, as it
 * may be inside its own `Task_SetResult`.
 */
static stock SSI_AsyncHoldInternal(TaskRecord:record, TaskRecord:joined, link) {
    SSI@asyncLink[link][E_TASK_LINK_NEXT]   = SSI@asyncTask[joined][E_TASK_LINKS];
    SSI@asyncLink[link][E_TASK_LINK_TARGET] = Task:SSI@asyncTask[record][E_TASK_TICKET];
    SSI@asyncLink[link][E_TASK_LINK_HOLD]   = true;
    SSI@asyncTask[joined][E_TASK_LINKS]     = link + 1;
    SSI@asyncTask[record][E_TASK_ONCE]      = false;
    SSI@asyncTask[record][E_TASK_HELD]     += 1;

    if (SSI@asyncTask[record][E_TASK_LOOSE]) {
        SSI@asyncTask[record][E_TASK_LOOSE] = false;
        Collection_Remove(TaskLoose, record);
    }
}

/**
 * Tells the joins waiting for a task that it is done or deleted, and lets go
 * of the tasks a `Task_All` holds.
 */
static stock SSI_AsyncLinksInternal(TaskRecord:record, bool:done) {
    new const
        ticket = SSI@asyncTask[record][E_TASK_TICKET]
    ;

    new
        next = SSI@asyncTask[record][E_TASK_LINKS]
    ;

    SSI@asyncTask[record][E_TASK_LINKS] = 0;

    while (next != 0) {
        new const
            link = next - 1,
            Task:target = SSI@asyncLink[link][E_TASK_LINK_TARGET],
            index = SSI@asyncLink[link][E_TASK_LINK_INDEX],
            TaskRecord:other = SSI_AsyncRecordInternal(target)
        ;

        next = SSI@asyncLink[link][E_TASK_LINK_NEXT];

        if (other == INVALID_TASK_RECORD) {
            SSI@asyncLinkFree[SSI@asyncLinkFreeCount++] = link;

            continue;
        }

        if (SSI@asyncLink[link][E_TASK_LINK_HOLD]) {
            SSI@asyncLinkFree[SSI@asyncLinkFreeCount++] = link;

            if (SSI@asyncTask[other][E_TASK_HELD] != 0 && --SSI@asyncTask[other][E_TASK_HELD] == 0) {
                SSI_AsyncLooseInternal(other);
            }

            continue;
        }

        if (SSI@asyncTask[other][E_TASK_DONE]) {
            SSI@asyncLinkFree[SSI@asyncLinkFreeCount++] = link;

            continue;
        }

        if (SSI@asyncTask[other][E_TASK_ANY]) {
            SSI@asyncLinkFree[SSI@asyncLinkFreeCount++] = link;

            if (done) {
                Task_SetResult(target, index);
            } else if (--SSI@asyncTask[other][E_TASK_REMAINING] == 0) {
                SSI_AsyncFreeInternal(other);
            }

            continue;
        }

        if (!done) {
            SSI@asyncLinkFree[SSI@asyncLinkFreeCount++] = link;
            SSI_AsyncFreeInternal(other);
        } else if (--SSI@asyncTask[other][E_TASK_REMAINING] == 0) {
            SSI@asyncLinkFree[SSI@asyncLinkFreeCount++] = link;
            Task_SetResult(target, 0);
        } else if (SSI@asyncTask[record][E_TASK_TICKET] == ticket && (SSI@asyncTask[record][E_TASK_ONCE] || SSI@asyncTask[record][E_TASK_HELD] != 0)) {
            SSI_AsyncHoldInternal(record, other, link);
        } else {
            SSI@asyncLinkFree[SSI@asyncLinkFreeCount++] = link;
        }
    }
}

static stock Task:SSI_AsyncJoinInternal(bool:any, frame) {
    new const
        count = SSI@Amx_Read(frame + 8) / 4
    ;

    new
        pending,
        held
    ;

    for (new i; i != count; ++i) {
        new const
            Task:task = Task:SSI@Amx_Read(SSI@Amx_Read(frame + 12 + i * 4)),
            TaskRecord:input = SSI_AsyncRecordInternal(task)
        ;

        if (input == INVALID_TASK_RECORD) {
            return Task:SSI_AsyncFailInternal("Task_All or Task_Any of something that is not a task", _:task);
        }

        if (!SSI@asyncTask[input][E_TASK_DONE]) {
            ++pending;
        } else if (any) {
            new const
                Task:joined = Task_New(true)
            ;

            Task_SetResult(joined, i);

            return joined;
        } else if (SSI@asyncTask[input][E_TASK_ONCE] || SSI@asyncTask[input][E_TASK_HELD] != 0) {
            ++held;
        }
    }

    if (pending + held > SSI@asyncLinkFreeCount + SSI_ASYNC_LINKS - SSI@asyncLinkHigh) {
        return Task:SSI_AsyncFailInternal("SSI_ASYNC_LINKS tasks are joined already", SSI_ASYNC_LINKS);
    }

    new const
        Task:joined = Task_New(true)
    ;

    if (joined == INVALID_TASK) {
        return INVALID_TASK;
    }

    if (pending == 0) {
        Task_SetResult(joined, any ? -1 : 0);

        return joined;
    }

    new const
        TaskRecord:record = TaskRecord:(_:joined % _:MAX_TASKS)
    ;

    SSI@asyncTask[record][E_TASK_ANY]       = any;
    SSI@asyncTask[record][E_TASK_REMAINING] = pending;

    for (new i; i != count; ++i) {
        new const
            TaskRecord:input = TaskRecord:(SSI@Amx_Read(SSI@Amx_Read(frame + 12 + i * 4)) % _:MAX_TASKS),
            bool:done = SSI@asyncTask[input][E_TASK_DONE]
        ;

        if (done && !SSI@asyncTask[input][E_TASK_ONCE] && SSI@asyncTask[input][E_TASK_HELD] == 0) {
            continue;
        }

        new const
            link = (SSI@asyncLinkFreeCount != 0) ? SSI@asyncLinkFree[--SSI@asyncLinkFreeCount] : SSI@asyncLinkHigh++
        ;

        if (done) {
            SSI_AsyncHoldInternal(input, record, link);

            continue;
        }

        SSI@asyncLink[link][E_TASK_LINK_NEXT]   = SSI@asyncTask[input][E_TASK_LINKS];
        SSI@asyncLink[link][E_TASK_LINK_TARGET] = joined;
        SSI@asyncLink[link][E_TASK_LINK_INDEX]  = i;
        SSI@asyncLink[link][E_TASK_LINK_HOLD]   = false;
        SSI@asyncTask[input][E_TASK_LINKS]      = link + 1;
    }

    return joined;
}

/**
 * Writes the string or the array of a task to an address, and gives the length
 * or the cells written. A task with neither leaves it as it is.
 */
static stock SSI_AsyncFillInternal(TaskRecord:record, address, size) {
    new const
        block = SSI@asyncTask[record][E_TASK_ARRAY] - 1
    ;

    if (size <= 0 || block == -1) {
        return 0;
    }

    new const
        held = SSI@asyncTask[record][E_TASK_ARRAY_SIZE]
    ;

    if (SSI@asyncTask[record][E_TASK_STRING]) {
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

static stock SSI_AsyncKeepArrayInternal(TaskRecord:record) {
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

    SSI@asyncTask[record][E_TASK_ARRAY] = block + 1;

    return block;
}

/**
 * Prints why and stops the callback with a run time error: an odd index is
 * always outside `none`, whatever the value. The array of an `await_arr`
 * refused is forgotten, or the next `await` of its task would fill it.
 */
static stock SSI_AsyncFailInternal(const reason[], value) {
    new
        none[1]
    ;

    SSI@asyncOutputTask = Task:0;
    printf("[async] %s (%i)", reason, value);

    return none[value | 1];
}

/**
 * The data address of the operand of the first `wanted` from a code address, to
 * write as the size of a `movs`. `0` when an unknown opcode comes first.
 */
static stock SSI_AsyncOperandInternal(address, wanted) {
    new
        opcode
    ;

    while ((opcode = SSI@Amx_Opcode(SSI@Amx_Read(address + SSI@amxCode))) != wanted) {
        if (opcode == -1) {
            return 0;
        }

        address += 4 + SSI@amxOperands[opcode] * 4;
    }

    return address + 4 + SSI@amxCode;
}

/**
 * The operands of an opcode that changes PRI alone, `-1` for any other.
 */
static stock SSI_AsyncPriOpInternal(cell) {
    if (cell == SSI@amxOpcode[SSI_ASYNC_OP_ADD] || cell == SSI@amxOpcode[SSI_ASYNC_OP_SUB] || cell == SSI@amxOpcode[SSI_ASYNC_OP_SUB_ALT] || cell == SSI@amxOpcode[SSI_ASYNC_OP_SMUL] || cell == SSI@amxOpcode[SSI_ASYNC_OP_UMUL]) {
        return 0;
    }

    if (cell == SSI@amxOpcode[SSI_ASYNC_OP_AND] || cell == SSI@amxOpcode[SSI_ASYNC_OP_OR] || cell == SSI@amxOpcode[SSI_ASYNC_OP_XOR] || cell == SSI@amxOpcode[SSI_ASYNC_OP_SHL] || cell == SSI@amxOpcode[SSI_ASYNC_OP_SHR] || cell == SSI@amxOpcode[SSI_ASYNC_OP_SSHR]) {
        return 0;
    }

    if (cell == SSI@amxOpcode[SSI_ASYNC_OP_NOT] || cell == SSI@amxOpcode[SSI_ASYNC_OP_NEG] || cell == SSI@amxOpcode[SSI_ASYNC_OP_INVERT] || cell == SSI@amxOpcode[SSI_ASYNC_OP_ZERO_PRI] || cell == SSI@amxOpcode[SSI_ASYNC_OP_INC_PRI] || cell == SSI@amxOpcode[SSI_ASYNC_OP_DEC_PRI]) {
        return 0;
    }

    if (cell == SSI@amxOpcode[SSI_ASYNC_OP_EQ] || cell == SSI@amxOpcode[SSI_ASYNC_OP_NEQ] || cell == SSI@amxOpcode[SSI_ASYNC_OP_SLESS] || cell == SSI@amxOpcode[SSI_ASYNC_OP_SLEQ] || cell == SSI@amxOpcode[SSI_ASYNC_OP_SGRTR] || cell == SSI@amxOpcode[SSI_ASYNC_OP_SGEQ]) {
        return 0;
    }

    if (cell == SSI@amxOpcode[SSI_ASYNC_OP_ADD_C] || cell == SSI@amxOpcode[SSI_ASYNC_OP_SMUL_C] || cell == SSI@amxOpcode[SSI_ASYNC_OP_CONST_PRI] || cell == SSI@amxOpcode[SSI_ASYNC_OP_EQ_C_PRI] || cell == SSI@amxOpcode[SSI_ASYNC_OP_SHL_C_PRI] || cell == SSI@amxOpcode[SSI_ASYNC_OP_SHR_C_PRI]) {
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

        if (cell == SSI@amxOpcode[SSI_ASYNC_OP_STOR_I] || cell == SSI@amxOpcode[SSI_ASYNC_OP_STRB_I]) {
            return alt;
        }

        if (operands != -1) {
            pri = -1;
            address += operands * 4;
        } else if (cell == SSI@amxOpcode[SSI_ASYNC_OP_POP_ALT]) {
            alt = popped++;
        } else if (cell == SSI@amxOpcode[SSI_ASYNC_OP_POP_PRI]) {
            pri = popped++;
        } else if (cell == SSI@amxOpcode[SSI_ASYNC_OP_MOVE_ALT]) {
            alt = pri;
        } else if (cell == SSI@amxOpcode[SSI_ASYNC_OP_MOVE_PRI]) {
            pri = alt;
        } else if (cell == SSI@amxOpcode[SSI_ASYNC_OP_XCHG]) {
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

            if (cell == SSI@amxOpcode[SSI_ASYNC_OP_PUSH_PRI]) {
                pushed = 1;
            } else if (operands != -1) {
                address += operands * 4;
            } else if (cell != SSI@amxOpcode[SSI_ASYNC_OP_POP_ALT] && cell != SSI@amxOpcode[SSI_ASYNC_OP_POP_PRI]) {
                return 0;
            }

            address += 4;

            continue;
        }

        if (cell == SSI@amxOpcode[SSI_ASYNC_OP_SYSREQ_N]) {
            return SSI@Amx_Read(address + 8 + SSI@amxCode) / 4 - pushed;
        }

        if (cell == SSI@amxOpcode[SSI_ASYNC_OP_PUSH_C]) {
            new const
                next = SSI@Amx_Read(address + 8 + SSI@amxCode)
            ;

            if (next == SSI@amxOpcode[SSI_ASYNC_OP_CALL] || next == SSI@amxOpcode[SSI_ASYNC_OP_SYSREQ_C]) {
                return SSI@Amx_Read(address + 4 + SSI@amxCode) / 4 - pushed;
            }
        } else if (cell != SSI@amxOpcode[SSI_ASYNC_OP_PUSH_S] && cell != SSI@amxOpcode[SSI_ASYNC_OP_PUSH_ADR] && cell != SSI@amxOpcode[SSI_ASYNC_OP_PUSH]) {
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
    if (SSI@asyncWait[wait][E_TASK_WAIT_ADDRESS] != -1) {
        new const
            stored = SSI@asyncWait[wait][E_TASK_WAIT_ADDRESS],
            below  = SSI@asyncWait[wait][E_TASK_WAIT_BELOW]
        ;

        if (below <= SSI@asyncImage[wait][stored] < below + span) {
            SSI@asyncImage[wait][stored] += top - span - below;
        }
    }

    if (SSI@asyncWait[wait][E_TASK_WAIT_OUTPUT_SIZE] != 0) {
        new const
            output = SSI@asyncWait[wait][E_TASK_WAIT_OUTPUT]
        ;

        SSI_AsyncFillInternal(SSI@asyncResumeRecord, SSI@asyncWait[wait][E_TASK_WAIT_IN_FRAME] ? image + output : output, SSI@asyncWait[wait][E_TASK_WAIT_OUTPUT_SIZE]);
        SSI@asyncWait[wait][E_TASK_WAIT_OUTPUT_SIZE] = 0;
    }

    __emit(jump resume_copy);
}

#if defined _streamer_included && defined STREAMER_ENABLE_TAGS
    /**
     * After the items of a streamer type were destroyed at once, deletes the
     * tasks of the ones that are gone.
     */
    static stock SSI_AsyncFreeGoneInternal(type) {
        for (new group; group != SSI_ASYNC_OWNER_GROUPS; ++group) {
            new
                next
            ;

            for (new at = SSI@asyncOwnerHead[group]; at != 0; at = next) {
                new const
                    TaskRecord:record = TaskRecord:(at - 1),
                    owner = SSI@asyncTask[record][E_TASK_OWNER],
                    tag = SSI@asyncTask[record][E_TASK_OWNER_TAG]
                ;

                new
                    bool:gone
                ;

                next = SSI@asyncTask[record][E_TASK_OWNER_NEXT];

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

                if (gone && SSI@asyncTask[record][E_TASK_OWNED]) {
                    SSI_AsyncFreeInternal(record);
                }
            }
        }
    }
#endif

/**
 * # External
 */

stock Task:Task_New(bool:once = false) {
    new
        TaskRecord:record,
        row,
        ticket
    ;

    __emit(
        load.pri SSI@asyncFreeCount,
        jzer task_new_high,
        dec.pri,
        stor.pri SSI@asyncFreeCount,
        const.alt SSI@asyncFree,
        lidx,
        stor.s.pri record,
        jump task_new_slot
    );

task_new_high:
    __emit(
        load.pri SSI@asyncTaskHigh,
        const.alt SSI_ASYNC_TASKS,
        jeq task_new_full,
        inc SSI@asyncTaskHigh,
        stor.s.pri record
    );

task_new_slot:
    __emit(
        load.s.pri record,
        const.alt SSI@asyncTask,
        idxaddr,
        move.alt,
        load.i,
        add,
        stor.s.pri row,
        load.i,
        neg,
        jzer task_new_first,
        const.alt SSI_ASYNC_TICKET_LIMIT,
        jsgrtr task_new_first,
        add.c SSI_ASYNC_TASKS,
        stor.s.pri ticket,
        jump task_new_ticket
    );

task_new_first:
    __emit(
        load.s.pri record,
        add.c SSI_ASYNC_TASKS,
        stor.s.pri ticket
    );

task_new_ticket:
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

    return Task:ticket;

task_new_full:
    return INVALID_TASK;
}

stock bool:Task_SetResult(Task:task, {_, bool, Float}:result) {
    new
        TaskRecord:record,
        row,
        wait,
        resumed
    ;

    __emit(
        load.s.pri task,
        const.alt SSI_ASYNC_TASKS,
        jsless set_result_none,
        load.s.alt task,
        const.pri SSI_ASYNC_TASKS,
        sdiv.alt,
        move.pri,
        stor.s.pri record,
        const.alt SSI@asyncTask,
        idxaddr,
        move.alt,
        load.i,
        add,
        stor.s.pri row,
        load.i,
        load.s.alt task,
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
        load.s.pri record,
        stor.pri SSI@asyncResumeRecord,
        push.s result,
        push.s wait,
        push.c 8,
        call SSI_AsyncResumeInternal,
        inc.s resumed,
        load.s.pri row,
        load.i,
        load.s.alt task,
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
        load.s.pri record,
        stor.i,
        inc SSI@asyncFreeCount
    );

set_result_kept:
    return true;

set_result_loose:
    SSI_AsyncLooseInternal(record);

    return true;

set_result_full:
    SSI_AsyncFreeInternal(record);

    return true;

set_result_links:
    SSI_AsyncLinksInternal(record, true);

    if (SSI@asyncTask[record][E_TASK_TICKET] != _:task) {
        return true;
    }

    __emit(jump set_result_next);

set_result_none:
    return false;
}

stock Task_Await(Task:task) {
    new
        TaskRecord:record,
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
        load.s.pri task,
        const.alt SSI_ASYNC_TASKS,
        jsless await_invalid,
        load.s.alt task,
        const.pri SSI_ASYNC_TASKS,
        sdiv.alt,
        move.pri,
        stor.s.pri record,
        const.alt SSI@asyncTask,
        idxaddr,
        move.alt,
        load.i,
        add,
        stor.s.pri row,
        load.i,
        load.s.alt task,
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
        push.s record,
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
        call Task_New,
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
    return SSI_AsyncFailInternal("await on something that is not a task", _:task);

await_output:
    if (SSI@asyncOutputTask == task) {
        outer = __emit(load.s.pri 0);
        below = __emit(lctrl 5) + 16;
        args  = SSI@Amx_Read(outer + 8);

        if (args < 0) {
            args = SSI@Amx_Read(SSI@Amx_Read(outer) + 8);
        }

        if (SSI_AsyncWhereInternal(below, outer - below + args + 12) == -1) {
            SSI@asyncOutputTask = Task:0;

            return SSI_AsyncFailInternal("the array of await_arr or await_str is not of the function that waits", SSI@asyncOutput);
        }

        SSI_AsyncFillInternal(record, SSI@asyncOutput, SSI@asyncOutputSize);
    }

    SSI@asyncOutputTask = Task:0;
    __emit(jump await_taken);

await_pending:
    if (SSI@asyncOutputTask == task) {
        new const
            where = SSI_AsyncWhereInternal(below, span)
        ;

        if (where == -1) {
            SSI@asyncOutputTask = Task:0;
            SSI@asyncWaitFree[SSI@asyncWaitFreeCount++] = wait;

            return SSI_AsyncFailInternal("the array of await_arr or await_str is not of the function that waits", SSI@asyncOutput);
        }

        SSI@asyncWait[wait][E_TASK_WAIT_OUTPUT]      = (where == 1) ? SSI@asyncOutput - below : SSI@asyncOutput;
        SSI@asyncWait[wait][E_TASK_WAIT_IN_FRAME]    = (where == 1);
        SSI@asyncWait[wait][E_TASK_WAIT_OUTPUT_SIZE] = SSI@asyncOutputSize;
    }

    SSI@asyncOutputTask = Task:0;
    __emit(jump await_linking);

await_init:
    SSI@Amx_Ready();
    SSI@asyncPatchSave = SSI_AsyncOperandInternal(__addressof(Task_Await), SSI_ASYNC_OP_MOVS);
    SSI@asyncPatchResume = SSI_AsyncOperandInternal(__addressof(SSI_AsyncResumeInternal), SSI_ASYNC_OP_MOVS);

    if (SSI@asyncPatchSave == 0 || SSI@asyncPatchResume == 0) {
        SSI@asyncPatchSave = 0;

        return SSI_AsyncFailInternal("the code of Task_Await is not as SSI\\async expects", 0);
    }

    __emit(jump await_ready);

await_large:
    return SSI_AsyncFailInternal("the function waiting has more cells than SSI_ASYNC_CELLS", span / 4);

await_site:
    if (SSI@Amx_Read(ret + SSI@amxCode) == SSI@amxOpcode[SSI_ASYNC_OP_HEAP]) {
        return SSI_AsyncFailInternal("await is an argument of a function with ...", ret);
    }

    if (SSI_AsyncPendingInternal(ret) > 0) {
        return SSI_AsyncFailInternal("await is an argument with others after it", ret);
    }

    SSI@asyncSite[(ret >>> 2) & (SSI_ASYNC_SITES - 1)][E_TASK_SITE_RETURN]  = ret;
    SSI@asyncSite[(ret >>> 2) & (SSI_ASYNC_SITES - 1)][E_TASK_SITE_ADDRESS] = SSI_AsyncStoreInternal(ret);

    __emit(jump await_known);

await_full:
    return SSI_AsyncFailInternal("MAX_TASK_WAITS functions are waiting already", MAX_TASK_WAITS);
}

stock bool:Task_SetResultArray(Task:task, const {_, bool, Float}:result[], size = sizeof (result)) {
    new const
        TaskRecord:record = SSI_AsyncRecordInternal(task)
    ;

    if (record == INVALID_TASK_RECORD) {
        return false;
    }

    if (SSI@asyncTask[record][E_TASK_DONE]) {
        return false;
    }

    if (!(0 <= size <= SSI_ASYNC_ARRAY_CELLS)) {
        return false;
    }

    new const
        block = SSI_AsyncKeepArrayInternal(record)
    ;

    if (block == -1) {
        return false;
    }

    SSI@asyncArray[block][0] = 0;
    memcpy(SSI@asyncArray[block], result, 0, size * 4, SSI_ASYNC_ARRAY_CELLS);
    SSI@asyncTask[record][E_TASK_ARRAY_SIZE] = size;
    SSI@asyncTask[record][E_TASK_STRING]     = false;

    return Task_SetResult(task, SSI@asyncArray[block][0]);
}

stock bool:Task_SetResultString(Task:task, const result[]) {
    new const
        TaskRecord:record = SSI_AsyncRecordInternal(task),
        length = strlen(result)
    ;

    if (record == INVALID_TASK_RECORD) {
        return false;
    }

    if (SSI@asyncTask[record][E_TASK_DONE]) {
        return false;
    }

    if (length >= SSI_ASYNC_ARRAY_CELLS) {
        return false;
    }

    new const
        block = SSI_AsyncKeepArrayInternal(record)
    ;

    if (block == -1) {
        return false;
    }

    SSI@asyncArray[block][0] = EOS;
    strcat(SSI@asyncArray[block], result, SSI_ASYNC_ARRAY_CELLS);
    SSI@asyncTask[record][E_TASK_ARRAY_SIZE] = length + 1;
    SSI@asyncTask[record][E_TASK_STRING]     = true;

    return Task_SetResult(task, SSI@asyncArray[block][0]);
}

stock Task_GetResultArray(Task:task, {_, bool, Float}:output[], size = sizeof (output)) {
    new const
        TaskRecord:record = SSI_AsyncRecordInternal(task)
    ;

    if (record == INVALID_TASK_RECORD) {
        return 0;
    }

    if (!SSI@asyncTask[record][E_TASK_DONE] || SSI@asyncTask[record][E_TASK_ARRAY] == 0) {
        return 0;
    }

    new const
        address = __emit(load.s.pri output)
    ;

    return SSI_AsyncFillInternal(record, address, size);
}

stock Task_GetResultString(Task:task, output[], size = sizeof (output)) {
    return Task_GetResultArray(task, output, size);
}

stock Task_Yield({_, bool, Float}:value) {
    SSI@asyncYield = value;
}

stock Task:SSI@Async_Output(Task:task, {_, bool, Float}:output[], size) {
    if (SSI_AsyncRecordInternal(task) != INVALID_TASK_RECORD) {
        SSI@asyncOutputTask = task;
        SSI@asyncOutput     = __emit(load.s.pri output);
        SSI@asyncOutputSize = size;
    }

    return task;
}

stock Task:SSI@Async_Return(Task:self, value) {
    new const
        Task:task = (self == SSI_ASYNC_FRESH) ? Task_New(true) : self
    ;

    Task_SetResult(task, value);

    return task;
}

stock Task:SSI@Async_ReturnString(Task:self, const value[]) {
    new const
        Task:task = (self == SSI_ASYNC_FRESH) ? Task_New(true) : self
    ;

    if (!Task_SetResultString(task, value)) {
        Task_SetResult(task, 0);
    }

    return task;
}

stock Task:SSI@Async_ReturnArray(Task:self, const {_, bool, Float}:value[], size = sizeof (value)) {
    new const
        Task:task = (self == SSI_ASYNC_FRESH) ? Task_New(true) : self
    ;

    if (!Task_SetResultArray(task, value, size)) {
        Task_SetResult(task, 0);
    }

    return task;
}

stock SSI@Async_End(Task:self) {
    new const
        Task:task = SSI@Async_Return(self, 0),
        outer     = __emit(load.s.pri 0)
    ;

    __emit(
        load.s.alt task,
        load.s.pri outer,
        sctrl 4,
        move.pri,
        retn
    );

    return 0;
}

stock bool:Task_Keep(Task:task) {
    new const
        TaskRecord:record = SSI_AsyncRecordInternal(task)
    ;

    if (record == INVALID_TASK_RECORD) {
        return false;
    }

    SSI@asyncTask[record][E_TASK_ONCE] = false;
    SSI@asyncTask[record][E_TASK_HELD] = 0;

    if (SSI@asyncTask[record][E_TASK_LOOSE]) {
        SSI@asyncTask[record][E_TASK_LOOSE] = false;
        Collection_Remove(TaskLoose, record);
    }

    return true;
}

stock Task:SSI@Async_Own(owner, tag, Task:task) {
    new const
        TaskRecord:record = SSI_AsyncRecordInternal(task)
    ;

    if (record == INVALID_TASK_RECORD) {
        return task;
    }

    if (SSI@asyncTask[record][E_TASK_OWNED]) {
        SSI_AsyncUnownInternal(record);
    }

    new const
        group = (owner ^ tag) & (SSI_ASYNC_OWNER_GROUPS - 1),
        head  = SSI@asyncOwnerHead[group]
    ;

    SSI@asyncTask[record][E_TASK_OWNED]      = true;
    SSI@asyncTask[record][E_TASK_OWNER]      = owner;
    SSI@asyncTask[record][E_TASK_OWNER_TAG]  = tag;
    SSI@asyncTask[record][E_TASK_OWNER_PREV] = 0;
    SSI@asyncTask[record][E_TASK_OWNER_NEXT] = head;

    if (head != 0) {
        SSI@asyncTask[TaskRecord:(head - 1)][E_TASK_OWNER_PREV] = _:record + 1;
    }

    SSI@asyncOwnerHead[group] = _:record + 1;

    return task;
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
            TaskRecord:record = TaskRecord:(at - 1)
        ;

        next = SSI@asyncTask[record][E_TASK_OWNER_NEXT];

        if (SSI@asyncTask[record][E_TASK_OWNER] != owner) {
            continue;
        }

        if (SSI@asyncTask[record][E_TASK_OWNER_TAG] != tag) {
            continue;
        }

        ++freed;

        if (SSI@asyncTask[record][E_TASK_OWNED]) {
            SSI_AsyncFreeInternal(record);
        }
    }

    return freed;
}

stock Task:Task_Ms(interval) {
    new const
        Task:task = Task_New(true)
    ;

    if (task == INVALID_TASK) {
        return INVALID_TASK;
    }

    SetTimerEx("@SSI_AsyncTimer", interval, false, "i", _:task);

    return task;
}

stock Task:Task_All(Task:...) {
    return SSI_AsyncJoinInternal(false, __emit(lctrl 5));
}

stock Task:Task_Any(Task:...) {
    return SSI_AsyncJoinInternal(true, __emit(lctrl 5));
}

stock bool:Task_IsValid(Task:task) {
    return SSI_AsyncRecordInternal(task) != INVALID_TASK_RECORD;
}

stock bool:Task_IsDone(Task:task) {
    new const
        TaskRecord:record = SSI_AsyncRecordInternal(task)
    ;

    if (record == INVALID_TASK_RECORD) {
        return false;
    }

    return SSI@asyncTask[record][E_TASK_DONE];
}

stock Task_Result(Task:task) {
    new const
        TaskRecord:record = SSI_AsyncRecordInternal(task)
    ;

    if (record == INVALID_TASK_RECORD) {
        return 0;
    }

    if (!SSI@asyncTask[record][E_TASK_DONE]) {
        return 0;
    }

    return SSI@asyncTask[record][E_TASK_RESULT];
}

stock bool:Task_Delete(Task:task) {
    new const
        TaskRecord:record = SSI_AsyncRecordInternal(task)
    ;

    if (record == INVALID_TASK_RECORD) {
        return false;
    }

    SSI_AsyncFreeInternal(record);

    return true;
}

stock Task_Count() {
    return SSI@asyncTaskHigh - SSI@asyncFreeCount;
}

stock Task_Waiting() {
    return SSI@asyncWaitHigh - SSI@asyncWaitFreeCount;
}

/**
 * # Calls
 */

public @SSI_AsyncTimer(Task:task) {
    Task_SetResult(task, 0);

    return 1;
}

public @SSI_AsyncSweep() {
    SSI@asyncSweeping = false;

    while (Collection_Count(TaskLoose) != 0) {
        new
            TaskRecord:record = INVALID_TASK_RECORD
        ;

        foreach (new TaskRecord:loose : TaskLoose) {
            record = loose;
            break;
        }

        SSI_AsyncFreeInternal(record);
    }

    return 1;
}

hook OnPlayerConnect@Async(playerid) {
    Task_FreeOwned(playerid);

    return 1;
}

hook OnPlayerDisconnect@Async(playerid, reason) {
    Task_FreeOwned(playerid);

    return 1;
}

hook native bool:DestroyVehicle@Async(vehicleid) {
    Task_FreeOwned(Vehicle:vehicleid);

    return DestroyVehicle(vehicleid);
}

hook native bool:DestroyObject@Async(objectid) {
    Task_FreeOwned(Object:objectid);

    return DestroyObject(objectid);
}

hook native bool:DestroyPickup@Async(pickup) {
    Task_FreeOwned(Pickup:pickup);

    return DestroyPickup(pickup);
}

#if defined _streamer_included && defined STREAMER_ENABLE_TAGS
    hook native DestroyDynamicObject@Async(STREAMER_TAG_OBJECT:objectid) {
        Task_FreeOwned(objectid);

        return DestroyDynamicObject(objectid);
    }

    hook native DestroyDynamicPickup@Async(STREAMER_TAG_PICKUP:pickupid) {
        Task_FreeOwned(pickupid);

        return DestroyDynamicPickup(pickupid);
    }

    hook native DestroyDynamicCP@Async(STREAMER_TAG_CP:checkpointid) {
        Task_FreeOwned(checkpointid);

        return DestroyDynamicCP(checkpointid);
    }

    hook native DestroyDynamicRaceCP@Async(STREAMER_TAG_RACE_CP:checkpointid) {
        Task_FreeOwned(checkpointid);

        return DestroyDynamicRaceCP(checkpointid);
    }

    hook native DestroyDynamicMapIcon@Async(STREAMER_TAG_MAP_ICON:iconid) {
        Task_FreeOwned(iconid);

        return DestroyDynamicMapIcon(iconid);
    }

    hook native DestroyDynamic3DTextLabel@Async(STREAMER_TAG_3D_TEXT_LABEL:id) {
        Task_FreeOwned(id);

        return DestroyDynamic3DTextLabel(id);
    }

    hook native DestroyDynamicArea@Async(STREAMER_TAG_AREA:areaid) {
        Task_FreeOwned(areaid);

        return DestroyDynamicArea(areaid);
    }

    hook native DestroyDynamicActor@Async(STREAMER_TAG_ACTOR:actorid) {
        Task_FreeOwned(actorid);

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
