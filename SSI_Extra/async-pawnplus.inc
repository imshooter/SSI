#if defined _INC_SSI_EXTRA_ASYNC_PAWNPLUS
    #endinput
#endif
#define _INC_SSI_EXTRA_ASYNC_PAWNPLUS

#include <SSI\server>
#include <PawnPlus>
#include <SSI\async>

/**
 * Tasks of PawnPlus waited for as async tasks, for a script that has both:
 *
 *     #include <SSI_Extra\async-pawnplus>
 *
 *     forward Task:FetchName(characterid);
 *
 *     Greet(playerid, characterid) {
 *         new
 *             name[MAX_PLAYER_NAME + 1]
 *         ;
 *
 *         await_str(name)<playerid> FetchName(characterid);
 *         SendClientMessage(playerid, -1, "Hello, %s!", name);
 *     }
 *
 * - A task becomes an async task where an async task is expected: in an
 *   `await`, an assignment or an argument. `AsyncTask_All` and `AsyncTask_Any`
 *   take async tasks in variables,
 *   `new AsyncTask:asyncTask = FetchName(characterid);`.
 * - The result is a cell, an array or a string, of at most
 *   `SSI_ASYNC_ARRAY_CELLS` cells.
 * - A task that fails deletes its async task, so the function waiting for it
 *   never goes on. Neither does one waiting for a task that was deleted.
 * - `await`, `async` and `return async` are those of SSI even with
 *   `PP_SYNTAX_AWAIT` and `PP_SYNTAX_ASYNC`, so an `async` function of the
 *   script gives an `AsyncTask:`. The functions of PawnPlus, as `task_await`,
 *   and its other syntax stay as they are.
 * - Include this, or PawnPlus, before `SSI\async`.
 */

/**
 * # Functions
 */

/**
 * @brief      Make an async task, made once, that gets the result of a task.
 *
 * @param      task  The task.
 *
 * @return     - the async task
 *             - `INVALID_ASYNC_TASK` when `MAX_ASYNC_TASKS` exist
 */
forward AsyncTask:operator=(Task:task);

/**
 * # Internal
 */

forward @SSI_AsyncPawnPlus(AsyncTask:asyncTask, Task:task);

static stock SSI_AsyncPawnPlusInternal(AsyncTask:asyncTask, Task:task) {
    if (task_faulted(task)) {
        AsyncTask_Delete(asyncTask);

        return;
    }

    static
        cells[SSI_ASYNC_ARRAY_CELLS]
    ;

    new const
        size = task_get_result_arr(task, cells)
    ;

    if (!AsyncTask_SetResultArray(asyncTask, cells, size)) {
        AsyncTask_SetResult(asyncTask, cells[0]);
    }
}

public @SSI_AsyncPawnPlus(AsyncTask:asyncTask, Task:task) {
    SSI_AsyncPawnPlusInternal(asyncTask, task);
}

/**
 * # External
 */

stock AsyncTask:operator=(Task:task) {
    new const
        AsyncTask:asyncTask = AsyncTask_New(true)
    ;

    if (task_completed(task) || task_faulted(task)) {
        SSI_AsyncPawnPlusInternal(asyncTask, task);
    } else {
        task_continue_with(task, #@SSI_AsyncPawnPlus, "ii", _:asyncTask, _:task);
    }

    return asyncTask;
}
