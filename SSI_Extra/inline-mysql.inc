#if defined _INC_SSI_EXTRA_INLINE_MYSQL
    #endinput
#endif
#define _INC_SSI_EXTRA_INLINE_MYSQL

#include <open.mp>
#include <mysql>
#include <SSI\inline>
#include <SSI\va>

/**
 * Queries of the mysql plugin answered by an inline:
 *
 *     #include <SSI_Extra\inline-mysql>
 *
 *     ShowAge(playerid, const name[]) {
 *         inline OnFound(error) {
 *             if (error != 0) {
 *                 @return;
 *             }
 *
 *             new
 *                 days
 *             ;
 *
 *             if (!Cache_GetValueNameInt(0, "days", days)) {
 *                 @return;
 *             }
 *
 *             SendClientMessage(playerid, -1, "Registered %i days ago.", days);
 *         }
 *
 *         MySQL_TQueryFormatInline(
 *             gDatabase,
 *             using inline OnFound,
 *             "SELECT DATEDIFF(NOW(), registered) AS days FROM accounts WHERE name = %q", name
 *         );
 *     }
 *
 * - `MySQL_TQueryInline` and `MySQL_TQueryFormatInline` run a query after the ones sent before it, and
 *   `MySQL_PQueryInline` and `MySQL_PQueryFormatInline` on the pool of the handle, in any order. The `F`
 *   ones format the query, with no length limit, so `%q` quotes and escapes a string.
 * - `MySQL_BuilderTQueryInline` and `MySQL_BuilderPQueryInline` send a query built with
 *   `MySQL_BuilderCreate`, `MySQL_StmtExecuteInline` runs a prepared statement once,
 *   `MySQL_BatchExecuteInline` sends a batch of its rows and `MySQL_TransactionExecuteInline` runs a
 *   transaction.
 * - The inline takes the error of the query, `0` when it ran, and the result is the active cache
 *   while it runs. It is called once. A failed query calls it only when its handle has
 *   `ERROR_CALLBACK`, so give that option to the handles these natives use.
 * - The inline keeps the arguments and locals of the function that started it, so the player id
 *   needs no passing. A player who left by then is still in it: check that the player is the same
 *   one when it matters.
 *
 * Passwords hashed and verified on the threads of the plugin, answered by an inline the same way:
 *
 *     Register(playerid, const password[]) {
 *         inline OnHashed(hash[MYSQL_HASH_LENGTH]) {
 *             if (hash[0] == EOS) {
 *                 @return;
 *             }
 *
 *             SavePassword(playerid, hash);
 *         }
 *
 *         MySQL_HashArgon2Inline(using inline OnHashed, password);
 *     }
 *
 *     Login(playerid, const password[], const hash[]) {
 *         inline OnVerified(bool:match) {
 *             if (!match) {
 *                 @return;
 *             }
 *
 *             SpawnPlayer(playerid);
 *         }
 *
 *         MySQL_VerifyPasswordInline(using inline OnVerified, password, hash);
 *     }
 */

/**
 * # Functions
 */

/**
 * @brief      Send a query to run after the ones sent before it, then call an inline with its error.
 *
 * @param      handle    The handle.
 * @param      callback  The inline, as `using inline Name`, taking the error, `0` when the query ran.
 * @param      query     The query.
 *
 * @return     - `true` the query is sent
 *             - `false` the inline is freed, when:
 *                 + it could not be captured
 *                 + `handle` does not exist
 *                 + a limit of the handle refused the query
 */
forward bool:MySQL_TQueryInline(MySQL:handle, Inline:callback<i>, const query[]);

/**
 * @brief      Format and send a query to run after the ones sent before it, then call an inline with
 *             its error.
 *
 * @param      handle    The handle.
 * @param      callback  The inline, as `using inline Name`, taking the error, `0` when the query ran.
 * @param      query     The query, formatted with the values after it.
 *
 * @return     - `true` the query is sent
 *             - `false` the inline is freed, when:
 *                 + it could not be captured
 *                 + `handle` does not exist or the format is not valid
 *                 + a limit of the handle refused the query
 */
forward bool:MySQL_TQueryFormatInline(MySQL:handle, Inline:callback<i>, const query[], MYSQL_TAGS:...);

/**
 * @brief      Send a query that any connection of the pool may run, out of order with the rest, then
 *             call an inline with its error.
 *
 * @param      handle    The handle.
 * @param      callback  The inline, as `using inline Name`, taking the error, `0` when the query ran.
 * @param      query     The query.
 *
 * @return     - `true` the query is sent
 *             - `false` the inline is freed, when:
 *                 + it could not be captured
 *                 + `handle` does not exist
 *                 + a limit of the handle refused the query
 */
forward bool:MySQL_PQueryInline(MySQL:handle, Inline:callback<i>, const query[]);

/**
 * @brief      Format and send a query that any connection of the pool may run, out of order with the
 *             rest, then call an inline with its error.
 *
 * @param      handle    The handle.
 * @param      callback  The inline, as `using inline Name`, taking the error, `0` when the query ran.
 * @param      query     The query, formatted with the values after it.
 *
 * @return     - `true` the query is sent
 *             - `false` the inline is freed, when:
 *                 + it could not be captured
 *                 + `handle` does not exist or the format is not valid
 *                 + a limit of the handle refused the query
 */
forward bool:MySQL_PQueryFormatInline(MySQL:handle, Inline:callback<i>, const query[], MYSQL_TAGS:...);

/**
 * @brief      Send a query built with `MySQL_BuilderCreate` after the ones sent before it, then call an
 *             inline with its error.
 *
 * @param      builder   The builder, which is forgotten once sent.
 * @param      callback  The inline, as `using inline Name`, taking the error, `0` when the query ran.
 *
 * @return     - `true` the query is sent
 *             - `false` the inline is freed, when:
 *                 + it could not be captured
 *                 + `builder` does not exist
 *                 + a limit of the handle refused it
 */
forward bool:MySQL_BuilderTQueryInline(Builder:builder, Inline:callback<i>);

/**
 * @brief      Send a query built with `MySQL_BuilderCreate` that any connection of the pool may run,
 *             then call an inline with its error.
 *
 * @param      builder   The builder, which is forgotten once sent.
 * @param      callback  The inline, as `using inline Name`, taking the error, `0` when the query ran.
 *
 * @return     - `true` the query is sent
 *             - `false` the inline is freed, when:
 *                 + it could not be captured
 *                 + `builder` does not exist
 *                 + a limit of the handle refused it
 */
forward bool:MySQL_BuilderPQueryInline(Builder:builder, Inline:callback<i>);

/**
 * @brief      Run a prepared statement once, after the queries sent before it, then call an inline
 *             with its error.
 *
 * @param      statement  The statement, from `MySQL_StmtPrepare`.
 * @param      callback   The inline, as `using inline Name`, taking the error, `0` when it ran.
 * @param      ...        A value for each specifier of the statement.
 *
 * @return     - `true` the statement is sent
 *             - `false` the inline is freed, when:
 *                 + it could not be captured
 *                 + `statement` does not exist or the values do not match it
 *                 + a limit of the handle refused it
 */
forward bool:MySQL_StmtExecuteInline(Statement:statement, Inline:callback<i>, MYSQL_TAGS:...);

/**
 * @brief      Send the rows of a batch, then call an inline with its error.
 *
 * @param      batch     The batch, which is forgotten once sent.
 * @param      callback  The inline, as `using inline Name`, taking the error, `0` when every row went
 *                       in.
 *
 * @return     - `true` the batch is sent
 *             - `false` the inline is freed, when:
 *                 + it could not be captured
 *                 + `batch` or its statement does not exist
 *                 + a limit of the handle refused it
 */
forward bool:MySQL_BatchExecuteInline(Batch:batch, Inline:callback<i>);

/**
 * @brief      Run a transaction, then call an inline with its error.
 *
 * @param      transaction  The transaction, which is forgotten once sent.
 * @param      callback     The inline, as `using inline Name`, taking the error, `0` when every step
 *                          applied.
 *
 * @return     - `true` the transaction is sent
 *             - `false` the inline is freed, when:
 *                 + it could not be captured
 *                 + `transaction` does not exist or is empty
 *                 + a limit of the handle refused it
 */
forward bool:MySQL_TransactionExecuteInline(Transaction:transaction, Inline:callback<i>);

/**
 * @brief      Hash a password with Argon2id, at the costs of `MySQL_Argon2Costs`, then call an inline
 *             with the hash.
 *
 * @param      callback  The inline, as `using inline Name`, taking the hash, empty when it failed.
 * @param      password  The password.
 *
 * @return     - `true` the work started
 *             - `false` the inline could not be captured, and is freed
 */
forward bool:MySQL_HashArgon2Inline(Inline:callback<s>, const password[]);

/**
 * @brief      Hash a password with bcrypt, at the cost of `MySQL_BcryptCost`, then call an inline with
 *             the hash.
 *
 * @param      callback  The inline, as `using inline Name`, taking the hash, empty when it failed.
 * @param      password  The password.
 *
 * @return     - `true` the work started
 *             - `false` the inline could not be captured, and is freed
 */
forward bool:MySQL_HashBcryptInline(Inline:callback<s>, const password[]);

/**
 * @brief      Verify a password against an Argon2 or bcrypt hash, then call an inline with whether
 *             they match.
 *
 * @param      callback  The inline, as `using inline Name`, taking whether they match. A hash that
 *                       cannot be read never matches.
 * @param      password  The password.
 * @param      hash      The hash.
 *
 * @return     - `true` the work started
 *             - `false` the inline could not be captured, and is freed
 */
forward bool:MySQL_VerifyPasswordInline(Inline:callback<i>, const password[], const hash[]);

/**
 * # Internal
 */

forward @SSI_MySQLAnswered(Inline:closure);
forward @SSI_MySQLHashed(Inline:closure, const hash[]);
forward @SSI_MySQLVerified(Inline:closure, bool:match);

/**
 * # External
 */

stock bool:MySQL_TQueryInline(MySQL:handle, Inline:callback<i>, const query[]) {
    new const
        Inline:closure = callback
    ;

    if (!Inline_IsValid(closure)) {
        return false;
    }

    if (mysql_tquery(handle, query, "@SSI_MySQLAnswered", "i", _:closure)) {
        return true;
    }

    Inline_Free(closure);

    return false;
}

stock bool:MySQL_TQueryFormatInline(MySQL:handle, Inline:callback<i>, const query[], MYSQL_TAGS:...) {
    new const
        Inline:closure = callback
    ;

    if (!Inline_IsValid(closure)) {
        return false;
    }

    if (mysql_tquery_format(handle, query, "@SSI_MySQLAnswered", "i", _:closure, ___(3))) {
        return true;
    }

    Inline_Free(closure);

    return false;
}

stock bool:MySQL_PQueryInline(MySQL:handle, Inline:callback<i>, const query[]) {
    new const
        Inline:closure = callback
    ;

    if (!Inline_IsValid(closure)) {
        return false;
    }

    if (mysql_pquery(handle, query, "@SSI_MySQLAnswered", "i", _:closure)) {
        return true;
    }

    Inline_Free(closure);

    return false;
}

stock bool:MySQL_PQueryFormatInline(MySQL:handle, Inline:callback<i>, const query[], MYSQL_TAGS:...) {
    new const
        Inline:closure = callback
    ;

    if (!Inline_IsValid(closure)) {
        return false;
    }

    if (mysql_pquery_format(handle, query, "@SSI_MySQLAnswered", "i", _:closure, ___(3))) {
        return true;
    }

    Inline_Free(closure);

    return false;
}

stock bool:MySQL_BuilderTQueryInline(Builder:builder, Inline:callback<i>) {
    new const
        Inline:closure = callback
    ;

    if (!Inline_IsValid(closure)) {
        return false;
    }

    if (mysql_builder_tquery(builder, "@SSI_MySQLAnswered", "i", _:closure)) {
        return true;
    }

    Inline_Free(closure);

    return false;
}

stock bool:MySQL_BuilderPQueryInline(Builder:builder, Inline:callback<i>) {
    new const
        Inline:closure = callback
    ;

    if (!Inline_IsValid(closure)) {
        return false;
    }

    if (mysql_builder_pquery(builder, "@SSI_MySQLAnswered", "i", _:closure)) {
        return true;
    }

    Inline_Free(closure);

    return false;
}

stock bool:MySQL_StmtExecuteInline(Statement:statement, Inline:callback<i>, MYSQL_TAGS:...) {
    new const
        Inline:closure = callback
    ;

    if (!Inline_IsValid(closure)) {
        return false;
    }

    if (mysql_stmt_execute(statement, "@SSI_MySQLAnswered", "i", _:closure, ___(2))) {
        return true;
    }

    Inline_Free(closure);

    return false;
}

stock bool:MySQL_BatchExecuteInline(Batch:batch, Inline:callback<i>) {
    new const
        Inline:closure = callback
    ;

    if (!Inline_IsValid(closure)) {
        return false;
    }

    if (mysql_batch_execute(batch, "@SSI_MySQLAnswered", "i", _:closure)) {
        return true;
    }

    Inline_Free(closure);

    return false;
}

stock bool:MySQL_TransactionExecuteInline(Transaction:transaction, Inline:callback<i>) {
    new const
        Inline:closure = callback
    ;

    if (!Inline_IsValid(closure)) {
        return false;
    }

    if (mysql_transaction_execute(transaction, "@SSI_MySQLAnswered", "i", _:closure)) {
        return true;
    }

    Inline_Free(closure);

    return false;
}

stock bool:MySQL_HashArgon2Inline(Inline:callback<s>, const password[]) {
    new const
        Inline:closure = callback
    ;

    if (!Inline_IsValid(closure)) {
        return false;
    }

    if (mysql_hash_argon2(password, "@SSI_MySQLHashed", "i", _:closure)) {
        return true;
    }

    Inline_Free(closure);

    return false;
}

stock bool:MySQL_HashBcryptInline(Inline:callback<s>, const password[]) {
    new const
        Inline:closure = callback
    ;

    if (!Inline_IsValid(closure)) {
        return false;
    }

    if (mysql_hash_bcrypt(password, "@SSI_MySQLHashed", "i", _:closure)) {
        return true;
    }

    Inline_Free(closure);

    return false;
}

stock bool:MySQL_VerifyPasswordInline(Inline:callback<i>, const password[], const hash[]) {
    new const
        Inline:closure = callback
    ;

    if (!Inline_IsValid(closure)) {
        return false;
    }

    if (mysql_verify_password(password, hash, "@SSI_MySQLVerified", "i", _:closure)) {
        return true;
    }

    Inline_Free(closure);

    return false;
}

/**
 * # Calls
 */

public @SSI_MySQLAnswered(Inline:closure) {
    Inline_CallOnce(closure, cache_get_errno());

    return 1;
}

public @SSI_MySQLHashed(Inline:closure, const hash[]) {
    Inline_CallOnce(closure, hash);

    return 1;
}

public @SSI_MySQLVerified(Inline:closure, bool:match) {
    Inline_CallOnce(closure, match);

    return 1;
}
