#define SSI_TESTS
#define SSI_TEST_EXIT

#include <open.mp>
#include <SSI_Extra\async-pg>
#include <SSI\test>
#include <SSI\hooks>

/**
 * Needs the omp-postgresql component and a PostgreSQL to write to. The service
 * file has a `test` profile for it and a `broken` one that goes nowhere. Run it
 * with `OMP_PG_MAX_JOBS=4` in the environment, so a burst waits for room.
 */

#define ORDER_QUERIES (40)

static
    gDatabase,
    gBroken,
    gConnected,
    gFailures,
    gFailedError,
    gFailedState[6],
    gAnswered,
    gOurJobsSeen,
    gRawClosed
;

hook OnGameModeInit() {
    gDatabase = Postgres_Connect("test");

    Postgres_Query(gDatabase, "DROP TABLE IF EXISTS ssi_pg_test");
    Postgres_Query(gDatabase, "CREATE TABLE ssi_pg_test (id serial PRIMARY KEY, name text NOT NULL, data jsonb)");

    return 1;
}

hook OnPostgresConnected(connection) {
    if (connection == gDatabase) {
        ++gConnected;
    }

    return 0;
}

hook OnPostgresQueryFailed(connection, error, const sqlstate[], const message[]) {
    #pragma unused connection, message

    ++gFailures;
    gFailedError = error;
    strcopy(gFailedState, sqlstate);

    return 0;
}

hook OnPostgresConnectionFailed(connection, const message[]) {
    if (connection != gBroken) {
        return 0;
    }

    Test_Log(2);
    ASSERT_LOG({1, 2});
    ASSERT_NE(message[0], EOS);
    Postgres_Close(connection);
    Test_Done();

    return 0;
}

hook OnPgComplete(job, context) {
    if (context == 8) {
        ++gRawClosed;
        pg_job_close(job);

        return 0;
    }

    if (context != 7) {
        ++gOurJobsSeen;

        return 0;
    }

    pg_job_close(job);
    Test_Done();

    return 0;
}

SendNumbered(n) {
    new const
        error = await Postgres_QueryAsync(gDatabase, "SELECT %i AS n", n)
    ;

    new
        value
    ;

    ASSERT_EQ(error, PG_ERROR_NONE);
    ASSERT(Postgres_GetInt(0, "n", value));
    ASSERT_EQ(value, n);
    ASSERT_EQ(gAnswered, n);

    if (++gAnswered == ORDER_QUERIES) {
        Test_Done();
    }
}

LogAnswer(connection) {
    new const
        error = await Postgres_QueryAsync(connection, "SELECT 1")
    ;

    ASSERT_EQ(error, PG_ERROR_CONNECTION);
    Test_Log(1);
}

SendAgain(connection) {
    await Postgres_QueryAsync(connection, "SELECT 1");

    new const
        error = await Postgres_QueryAsync(connection, "SELECT 1")
    ;

    ASSERT_EQ(error, -1);
    Test_Log(2);
}

test ConnectsAndRunsQueries() {
    new
        rows
    ;

    ASSERT_NE(gDatabase, 0);
    Test_Async(5000);

    new const
        error = await Postgres_QueryAsync(gDatabase, "SELECT count(*)::int AS rows FROM ssi_pg_test")
    ;

    ASSERT_EQ(error, PG_ERROR_NONE);
    ASSERT_EQ(gConnected, 1);
    ASSERT(Postgres_GetInt(0, "rows", rows));
    ASSERT_EQ(rows, 0);
    Test_Done();
}

test BindsEveryKind() {
    new const
        name[] = "O'Brien \"x\"",
        uuid[] = "0123abcd-4567-ef01-89ab-2345cdef6789",
        json[] = "{\"amount\": 12}"
    ;

    new
        number,
        Float:ratio,
        bool:flag,
        text[32],
        key[37],
        document[64]
    ;

    Test_Async(3000);

    new const
        error = await Postgres_QueryAsync(gDatabase, "SELECT %i AS i, %f AS f, %b AS b, %s AS s, %u::text AS u, %j::text AS j", -42, 2.5, true, name, uuid, json)
    ;

    ASSERT_EQ(error, PG_ERROR_NONE);
    ASSERT_EQ(Postgres_Rows(), 1);
    ASSERT(Postgres_GetInt(0, "i", number));
    ASSERT_EQ(number, -42);
    ASSERT(Postgres_GetFloat(0, "f", ratio));
    ASSERT_NEAR(ratio, 2.5, 0.0001);
    ASSERT(Postgres_GetBool(0, "b", flag));
    ASSERT(flag);
    ASSERT(Postgres_GetString(0, "s", text));
    ASSERT_SAME(text, name);
    ASSERT(Postgres_GetString(0, "u", key));
    ASSERT_SAME(key, uuid);
    ASSERT(Postgres_GetString(0, "j", document));
    ASSERT_SAME(document, json);
    ASSERT_FALSE(Postgres_IsNull(0, "s"));
    ASSERT_FALSE(Postgres_GetInt(0, "missing", number));
    Test_Done();
}

test KeepsAccents() {
    new
        name[16] = { 'J', 'o', 0xE3, 'o', ' ', 0x80, 0 },
        json[32] = { '{', '"', 'n', '"', ':', ' ', '"', 0xC7, 0xE9, '"', '}', 0 },
        named[8] = { 0xC7, 0xE9, 0 },
        back[16],
        length,
        bytes
    ;

    Test_Async(3000);

    new const
        AsyncTask:asyncTask = Postgres_QueryAsync(gDatabase, "SELECT %s AS name, length(%s) AS length, octet_length(%s) AS bytes, %j->>'n' AS inner", name, name, name, json),
        error = AsyncTask_Await(asyncTask)
    ;

    ASSERT_EQ(error, PG_ERROR_NONE);
    ASSERT(Postgres_GetString(0, "name", back));
    ASSERT_SAME(back, name);
    ASSERT(Postgres_GetInt(0, "length", length));
    ASSERT_EQ(length, 6);
    ASSERT(Postgres_GetInt(0, "bytes", bytes));
    ASSERT_EQ(bytes, 9);
    ASSERT(Postgres_GetString(0, "inner", back));
    ASSERT_SAME(back, named);
    Test_Done();
}

test WritesWithoutAwait() {
    new
        name[32]
    ;

    Test_Async(3000);
    ASSERT(Postgres_Query(gDatabase, "INSERT INTO ssi_pg_test (name) VALUES (%s)", "first"));

    new const
        error = await Postgres_QueryAsync(gDatabase, "SELECT name, data FROM ssi_pg_test WHERE name = %s", "first")
    ;

    ASSERT_EQ(error, PG_ERROR_NONE);
    ASSERT_EQ(Postgres_Rows(), 1);
    ASSERT(Postgres_GetString(0, "name", name));
    ASSERT_SAME(name, "first");
    ASSERT(Postgres_IsNull(0, "data"));
    Test_Done();
}

test CountsChangesAndReturns() {
    new const
        json[] = "{\"x\": 1}"
    ;

    new
        id
    ;

    Test_Async(3000);

    new const
        error = await Postgres_QueryAsync(gDatabase, "UPDATE ssi_pg_test SET data = %j WHERE name = %s RETURNING id", json, "first")
    ;

    ASSERT_EQ(error, PG_ERROR_NONE);
    ASSERT_EQ(Postgres_AffectedRows(), 1);
    ASSERT(Postgres_GetInt(0, "id", id));
    ASSERT_GT(id, 0);
    Test_Done();
}

test WritesPercent() {
    new
        text[16]
    ;

    Test_Async(3000);

    new const
        error = await Postgres_QueryAsync(gDatabase, "SELECT '50%%' AS text WHERE 'first' LIKE %s", "fi%")
    ;

    ASSERT_EQ(error, PG_ERROR_NONE);
    ASSERT_EQ(Postgres_Rows(), 1);
    ASSERT(Postgres_GetString(0, "text", text));
    ASSERT_SAME(text, "50%");
    Test_Done();
}

test RefusesBadQueries() {
    ASSERT_EQ(AsyncTask_Result(Postgres_QueryAsync(gDatabase, "SELECT %d", 1)), -1);
    ASSERT_EQ(AsyncTask_Result(Postgres_QueryAsync(gDatabase, "SELECT %e", "x")), -1);
    ASSERT_EQ(AsyncTask_Result(Postgres_QueryAsync(gDatabase, "SELECT '%s'", "x")), -1);
    ASSERT_EQ(AsyncTask_Result(Postgres_QueryAsync(gDatabase, "SELECT %i, %i", 1)), -1);
    ASSERT_EQ(AsyncTask_Result(Postgres_QueryAsync(gDatabase, "SELECT %i", 1, 2)), -1);
    ASSERT_EQ(AsyncTask_Result(Postgres_QueryAsync(99, "SELECT 1")), -1);
    ASSERT_FALSE(Postgres_Query(gDatabase, "SELECT %d", 1));
}

test FailureGivesTheError() {
    new
        code[6]
    ;

    gFailures = 0;
    Test_Async(3000);

    new const
        error = await Postgres_QueryAsync(gDatabase, "SELECT * FROM no_such_table")
    ;

    ASSERT_EQ(error, PG_ERROR_SQL);
    ASSERT(Postgres_GetErrorState(code));
    ASSERT_SAME(code, "42P01");
    ASSERT_EQ(gFailures, 1);
    ASSERT_EQ(gFailedError, PG_ERROR_SQL);
    ASSERT_SAME(gFailedState, "42P01");
    Test_Done();
}

test KeepsOrderWhenFull() {
    gAnswered = 0;
    Test_Async(10000);

    for (new i; i != ORDER_QUERIES; ++i) {
        SendNumbered(i);
    }
}

test ResultEndsWithTheAnswer() {
    new
        text[8]
    ;

    ASSERT_EQ(Postgres_Rows(), 0);
    ASSERT_FALSE(Postgres_GetString(0, "n", text));
}

test LeavesOtherJobs() {
    Test_Async(3000);
    ASSERT_NE(pg_query(gDatabase, "SELECT 1", 0, 0, 7), 0);
}

test OurJobsStayHidden() {
    ASSERT_EQ(gOurJobsSeen, 0);
}

test RawJobsMakeRoom() {
    Test_Async(5000);

    for (new i; i != 4; ++i) {
        ASSERT_NE(pg_query(gDatabase, "SELECT pg_sleep(0.05)", 0, 0, 8), 0);
    }

    new const
        error = await Postgres_QueryAsync(gDatabase, "SELECT 1")
    ;

    ASSERT_EQ(error, PG_ERROR_NONE);
    ASSERT_GT(gRawClosed, 0);
    Test_Done();
}

test CloseAnswersWaiting() {
    new const
        connection = Postgres_Connect("test")
    ;

    ASSERT_NE(connection, 0);
    LogAnswer(connection);
    SendAgain(connection);
    LogAnswer(connection);
    ASSERT(Postgres_Close(connection));
    ASSERT_LOG({1, 2, 1});
}

test FailedConnectionAnswers() {
    Test_Async(20000);
    gBroken = Postgres_Connect("broken");
    ASSERT_NE(gBroken, 0);
    LogAnswer(gBroken);
}

test NothingIsLeft() {
    ASSERT_EQ(AsyncTask_Waiting(), 0);
}

hook OnTestsFinished(tests, checks, fails) {
    pg_query(gDatabase, "DROP TABLE IF EXISTS ssi_pg_test", .notify = false);

    return 0;
}

main() {
}
