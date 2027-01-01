#if defined _INC_SSI_EXTRA_ASYNC_PAWNPLUS
    #endinput
#endif
#define _INC_SSI_EXTRA_ASYNC_PAWNPLUS

#include <SSI\server>
#include <PawnPlus>
#include <SSI\async>

/**
 * Tasks of PawnPlus waited for as promises, for a script that has both:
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
 * - A task becomes a promise where a promise is expected: in an `await`, an
 *   assignment or an argument. `Promise_All` and `Promise_Any` take promises in
 *   variables, `new Promise:promise = FetchName(characterid);`.
 * - The result is a cell, an array or a string, of at most
 *   `SSI_ASYNC_ARRAY_CELLS` cells.
 * - A task that fails deletes its promise, so the function waiting for it never
 *   goes on. Neither does one waiting for a task that was deleted.
 * - `await`, `async` and `return async` are those of SSI even with
 *   `PP_SYNTAX_AWAIT` and `PP_SYNTAX_ASYNC`, so an `async` function of the
 *   script gives a `Promise:`. The functions of PawnPlus, as `task_await`, and
 *   its other syntax stay as they are.
 * - Include this, or PawnPlus, before `SSI\async`.
 */

/**
 * # Functions
 */

/**
 * @brief      Make a promise, made once, that gets the result of a task.
 *
 * @param      task  The task.
 *
 * @return     - the promise
 *             - `INVALID_PROMISE` when `MAX_PROMISES` exist
 */
forward Promise:operator=(Task:task);

/**
 * # Internal
 */

forward @SSI_AsyncPawnPlus(Promise:promise, Task:task);

static stock SSI_AsyncPawnPlusInternal(Promise:promise, Task:task) {
    if (task_faulted(task)) {
        Promise_Delete(promise);

        return;
    }

    static
        cells[SSI_ASYNC_ARRAY_CELLS]
    ;

    new const
        size = task_get_result_arr(task, cells)
    ;

    if (!Promise_SetResultArray(promise, cells, size)) {
        Promise_SetResult(promise, cells[0]);
    }
}

public @SSI_AsyncPawnPlus(Promise:promise, Task:task) {
    SSI_AsyncPawnPlusInternal(promise, task);
}

/**
 * # External
 */

stock Promise:operator=(Task:task) {
    new const
        Promise:promise = Promise_New(true)
    ;

    if (task_completed(task) || task_faulted(task)) {
        SSI_AsyncPawnPlusInternal(promise, task);
    } else {
        task_continue_with(task, #@SSI_AsyncPawnPlus, "ii", _:promise, _:task);
    }

    return promise;
}
