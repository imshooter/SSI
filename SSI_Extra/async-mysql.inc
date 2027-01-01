#if defined _INC_SSI_EXTRA_ASYNC_MYSQL
    #endinput
#endif
#define _INC_SSI_EXTRA_ASYNC_MYSQL

#include <SSI\server>
#include <mysql>
#include <SSI\async>
#include <SSI\va>

/**
 * Queries of the mysql component waited for with `await`:
 *
 *     #include <SSI_Extra\async-mysql>
 *
 *     LoadMoney(playerid) {
 *         new const
 *             error = await MySQL_ThreadedQueryAsync(gDatabase, "SELECT money FROM players WHERE id = %i", gPlayerID[playerid])
 *         ;
 *
 *         if (error != 0) {
 *             return;
 *         }
 *
 *         new
 *             money
 *         ;
 *
 *         Cache_GetValueNameInt(0, "money", money);
 *         GivePlayerMoney(playerid, money);
 *     }
 *
 * - The async task gets the error number of the query, `0` when it ran. The
 *   function goes on inside the answer of the query, so the `Cache_*` functions
 *   read its result until the next `await` or the end of the function.
 * - The query runs on the thread of the component and the server goes on in
 *   the meantime, as with any threaded query.
 * - `MySQL_ThreadedQueryAsync` runs after the queries sent before it, and
 *   `MySQL_ParallelQueryAsync` on a connection of the pool.
 * - A failed query gets its error only when its handle has `ERROR_CALLBACK`.
 *   Without it the component calls `OnQueryError` alone and the function
 *   never goes on, so give that option to the handles these natives use.
 * - `MySQL_ThreadedQueryBuilderAsync` and `MySQL_ParallelQueryBuilderAsync`
 *   send a query built with `MySQL_CreateBuilder`,
 *   `MySQL_ExecuteStatementAsync` runs a prepared statement once,
 *   `MySQL_ExecuteBatchAsync` sends a batch of its rows and
 *   `MySQL_ExecuteTransactionAsync` runs a transaction.
 * - A query that cannot be sent gives an async task done with `-1`.
 *
 * Passwords hashed and verified on the threads of the component, waited for
 * the same way:
 *
 *     Register(playerid, const password[]) {
 *         new
 *             hash[MYSQL_HASH_LENGTH]
 *         ;
 *
 *         new const
 *             hashed = await_str(hash) MySQL_HashArgon2Async(password)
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
 *             match = await MySQL_VerifyPasswordAsync(password, hash)
 *         ;
 *
 *         if (match) {
 *             SpawnPlayer(playerid);
 *         }
 *     }
 *
 * - A hash is the string of its async task, read by `await_str` or
 *   `AsyncTask_GetResultString`, and the `await` gives its first character. `0`
 *   is a hash that failed or could not be asked.
 * - A check gives `1` when the password matches and `0` when it does not or
 *   could not be asked, so a failure never lets a password in.
 */

/**
 * # Header
 */

#if SSI_ASYNC_ARRAY_CELLS < MYSQL_HASH_LENGTH
    #error SSI_ASYNC_ARRAY_CELLS is below MYSQL_HASH_LENGTH, so a hash does not fit an async task.
#endif

/**
 * # Functions
 */

/**
 * @brief      Send a query after the ones sent before it, and give the async
 *             task of its answer.
 *
 * @param      handle  The connection.
 * @param      query   The query, formatted with the values after it.
 * @param      ...     Values for `query`.
 *
 * @return     - the async task, made once, that gets the error number
 *             - `INVALID_ASYNC_TASK` when `MAX_ASYNC_TASKS` exist
 */
forward AsyncTask:MySQL_ThreadedQueryAsync(MySQL:handle, const query[], MYSQL_TAGS:...);

/**
 * @brief      Send a query on a connection of the pool, and give the async task
 *             of its answer.
 *
 * @param      handle  The connection.
 * @param      query   The query, formatted with the values after it.
 * @param      ...     Values for `query`.
 *
 * @return     - the async task, made once, that gets the error number
 *             - `INVALID_ASYNC_TASK` when `MAX_ASYNC_TASKS` exist
 */
forward AsyncTask:MySQL_ParallelQueryAsync(MySQL:handle, const query[], MYSQL_TAGS:...);

/**
 * @brief      Send a query built with `MySQL_CreateBuilder` after the ones sent
 *             before it, and give the async task of its answer.
 *
 * @param      builder  The builder, sent and forgotten.
 *
 * @return     - the async task, made once, that gets the error number
 *             - `INVALID_ASYNC_TASK` when `MAX_ASYNC_TASKS` exist
 */
forward AsyncTask:MySQL_ThreadedQueryBuilderAsync(Builder:builder);

/**
 * @brief      Send a query built with `MySQL_CreateBuilder` on a connection of
 *             the pool, and give the async task of its answer.
 *
 * @param      builder  The builder, sent and forgotten.
 *
 * @return     - the async task, made once, that gets the error number
 *             - `INVALID_ASYNC_TASK` when `MAX_ASYNC_TASKS` exist
 */
forward AsyncTask:MySQL_ParallelQueryBuilderAsync(Builder:builder);

/**
 * @brief      Run a prepared statement once, and give the async task of its
 *             answer.
 *
 * @param      statement  The statement.
 * @param      ...        A value for each of its `?`.
 *
 * @return     - the async task, made once, that gets the error number
 *             - `INVALID_ASYNC_TASK` when `MAX_ASYNC_TASKS` exist
 */
forward AsyncTask:MySQL_ExecuteStatementAsync(Statement:statement, MYSQL_TAGS:...);

/**
 * @brief      Send the rows of a batch, and give the async task of its answer.
 *
 * @param      batch  The batch.
 *
 * @return     - the async task, made once, that gets the error number
 *             - `INVALID_ASYNC_TASK` when `MAX_ASYNC_TASKS` exist
 */
forward AsyncTask:MySQL_ExecuteBatchAsync(Batch:batch);

/**
 * @brief      Run a transaction, and give the async task of its answer.
 *
 * @param      transaction  The transaction.
 *
 * @return     - the async task, made once, that gets the error number
 *             - `INVALID_ASYNC_TASK` when `MAX_ASYNC_TASKS` exist
 */
forward AsyncTask:MySQL_ExecuteTransactionAsync(Transaction:transaction);

/**
 * @brief      Hash a password with Argon2, and give the async task of the hash.
 *
 * @param      password  The password.
 *
 * @return     - the async task, made once, that gets the hash as its string,
 *               `0` without
 *             - `INVALID_ASYNC_TASK` when `MAX_ASYNC_TASKS` exist
 */
forward AsyncTask:MySQL_HashArgon2Async(const password[]);

/**
 * @brief      Hash a password with bcrypt, and give the async task of the hash.
 *
 * @param      password  The password.
 *
 * @return     - the async task, made once, that gets the hash as its string,
 *               `0` without
 *             - `INVALID_ASYNC_TASK` when `MAX_ASYNC_TASKS` exist
 */
forward AsyncTask:MySQL_HashBcryptAsync(const password[]);

/**
 * @brief      Check a password against a hash, and give the async task of the
 *             answer.
 *
 * @param      password  The password.
 * @param      hash      The hash, of Argon2 or bcrypt.
 *
 * @return     - the async task, made once, that gets `1` when it matches and
 *               `0` when it does not
 *             - `INVALID_ASYNC_TASK` when `MAX_ASYNC_TASKS` exist
 */
forward AsyncTask:MySQL_VerifyPasswordAsync(const password[], const hash[]);

/**
 * # Internal
 */

forward @SSI_AsyncMySQLAnswered(AsyncTask:asyncTask);
forward @SSI_AsyncMySQLHashed(AsyncTask:asyncTask, const hash[]);
forward @SSI_AsyncMySQLVerified(AsyncTask:asyncTask, bool:match);

/**
 * # External
 */

stock AsyncTask:MySQL_ThreadedQueryAsync(MySQL:handle, const query[], MYSQL_TAGS:...) {
    new const
        AsyncTask:asyncTask = AsyncTask_New(true)
    ;

    if (asyncTask == INVALID_ASYNC_TASK) {
        return INVALID_ASYNC_TASK;
    }

    if (!mysql_tquery_format(handle, query, "@SSI_AsyncMySQLAnswered", "i", _:asyncTask, ___(2))) {
        AsyncTask_SetResult(asyncTask, -1);
    }

    return asyncTask;
}

stock AsyncTask:MySQL_ParallelQueryAsync(MySQL:handle, const query[], MYSQL_TAGS:...) {
    new const
        AsyncTask:asyncTask = AsyncTask_New(true)
    ;

    if (asyncTask == INVALID_ASYNC_TASK) {
        return INVALID_ASYNC_TASK;
    }

    if (!mysql_pquery_format(handle, query, "@SSI_AsyncMySQLAnswered", "i", _:asyncTask, ___(2))) {
        AsyncTask_SetResult(asyncTask, -1);
    }

    return asyncTask;
}

stock AsyncTask:MySQL_ThreadedQueryBuilderAsync(Builder:builder) {
    new const
        AsyncTask:asyncTask = AsyncTask_New(true)
    ;

    if (asyncTask == INVALID_ASYNC_TASK) {
        return INVALID_ASYNC_TASK;
    }

    if (!mysql_builder_tquery(builder, "@SSI_AsyncMySQLAnswered", "i", _:asyncTask)) {
        AsyncTask_SetResult(asyncTask, -1);
    }

    return asyncTask;
}

stock AsyncTask:MySQL_ParallelQueryBuilderAsync(Builder:builder) {
    new const
        AsyncTask:asyncTask = AsyncTask_New(true)
    ;

    if (asyncTask == INVALID_ASYNC_TASK) {
        return INVALID_ASYNC_TASK;
    }

    if (!mysql_builder_pquery(builder, "@SSI_AsyncMySQLAnswered", "i", _:asyncTask)) {
        AsyncTask_SetResult(asyncTask, -1);
    }

    return asyncTask;
}

stock AsyncTask:MySQL_ExecuteStatementAsync(Statement:statement, MYSQL_TAGS:...) {
    new const
        AsyncTask:asyncTask = AsyncTask_New(true)
    ;

    if (asyncTask == INVALID_ASYNC_TASK) {
        return INVALID_ASYNC_TASK;
    }

    if (!mysql_stmt_execute(statement, "@SSI_AsyncMySQLAnswered", "i", _:asyncTask, ___(1))) {
        AsyncTask_SetResult(asyncTask, -1);
    }

    return asyncTask;
}

stock AsyncTask:MySQL_ExecuteBatchAsync(Batch:batch) {
    new const
        AsyncTask:asyncTask = AsyncTask_New(true)
    ;

    if (asyncTask == INVALID_ASYNC_TASK) {
        return INVALID_ASYNC_TASK;
    }

    if (!mysql_batch_execute(batch, "@SSI_AsyncMySQLAnswered", "i", _:asyncTask)) {
        AsyncTask_SetResult(asyncTask, -1);
    }

    return asyncTask;
}

stock AsyncTask:MySQL_ExecuteTransactionAsync(Transaction:transaction) {
    new const
        AsyncTask:asyncTask = AsyncTask_New(true)
    ;

    if (asyncTask == INVALID_ASYNC_TASK) {
        return INVALID_ASYNC_TASK;
    }

    if (!mysql_transaction_execute(transaction, "@SSI_AsyncMySQLAnswered", "i", _:asyncTask)) {
        AsyncTask_SetResult(asyncTask, -1);
    }

    return asyncTask;
}

stock AsyncTask:MySQL_HashArgon2Async(const password[]) {
    new const
        AsyncTask:asyncTask = AsyncTask_New(true)
    ;

    if (asyncTask == INVALID_ASYNC_TASK) {
        return INVALID_ASYNC_TASK;
    }

    if (!mysql_hash_argon2(password, "@SSI_AsyncMySQLHashed", "i", _:asyncTask)) {
        AsyncTask_SetResult(asyncTask, 0);
    }

    return asyncTask;
}

stock AsyncTask:MySQL_HashBcryptAsync(const password[]) {
    new const
        AsyncTask:asyncTask = AsyncTask_New(true)
    ;

    if (asyncTask == INVALID_ASYNC_TASK) {
        return INVALID_ASYNC_TASK;
    }

    if (!mysql_hash_bcrypt(password, "@SSI_AsyncMySQLHashed", "i", _:asyncTask)) {
        AsyncTask_SetResult(asyncTask, 0);
    }

    return asyncTask;
}

stock AsyncTask:MySQL_VerifyPasswordAsync(const password[], const hash[]) {
    new const
        AsyncTask:asyncTask = AsyncTask_New(true)
    ;

    if (asyncTask == INVALID_ASYNC_TASK) {
        return INVALID_ASYNC_TASK;
    }

    if (!mysql_verify_password(password, hash, "@SSI_AsyncMySQLVerified", "i", _:asyncTask)) {
        AsyncTask_SetResult(asyncTask, 0);
    }

    return asyncTask;
}

/**
 * # Calls
 */

public @SSI_AsyncMySQLAnswered(AsyncTask:asyncTask) {
    AsyncTask_SetResult(asyncTask, cache_get_errno());

    return 1;
}

public @SSI_AsyncMySQLHashed(AsyncTask:asyncTask, const hash[]) {
    if (!AsyncTask_SetResultString(asyncTask, hash)) {
        AsyncTask_SetResult(asyncTask, 0);
    }

    return 1;
}

public @SSI_AsyncMySQLVerified(AsyncTask:asyncTask, bool:match) {
    AsyncTask_SetResult(asyncTask, _:match);

    return 1;
}
