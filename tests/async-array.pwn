#define SSI_TESTS
#define SSI_TEST_EXIT
#define SSI_ASYNC_ARRAYS (4)
#define SSI_ASYNC_ARRAY_CELLS (16)

#include <open.mp>
#include <SSI\async>
#include <SSI\test>

forward @After(AsyncTask:asyncTask);
public @After(AsyncTask:asyncTask) {
    AsyncTask_SetResult(asyncTask, 0);
}

AsyncTask:After(interval) {
    new const
        AsyncTask:asyncTask = AsyncTask_New(true)
    ;

    SetTimerEx("@After", interval, false, "i", _:asyncTask);

    return asyncTask;
}

/**
 * Array and string results: set and read, await_str and await_arr into locals
 * after the frame moved, into a global, with an owner, from async functions,
 * nested and at once, the kind kept by the async task, and the limits of the
 * pool.
 */

static
    AsyncTask:gAsyncTask = INVALID_ASYNC_TASK,
    gGlobal[4]
;

AsyncTask:CurrentAsyncTask() {
    return gAsyncTask;
}

AsyncTask:FetchLater() {
    gAsyncTask = AsyncTask_New(true);

    return gAsyncTask;
}

ResumeDeepString(const text[]) {
    new
        pad[40]
    ;

    pad[39] = 1;
    AsyncTask_SetResultString(gAsyncTask, text);
}

ResumeDeepArray(const cells[], size = sizeof (cells)) {
    new
        pad[40]
    ;

    pad[39] = 1;
    AsyncTask_SetResultArray(gAsyncTask, cells, size);
}

WaitsForString() {
    new
        before = 11,
        name[8],
        after = 22
    ;

    new const
        length = AsyncTask_AwaitString(gAsyncTask, name)
    ;

    Test_Log(length);
    Test_Log(strlen(name));
    Test_Log(name[0]);
    Test_Log(name[6]);
    Test_Log(name[7]);
    Test_Log(before + after);
}

WaitsForArray() {
    new
        cells[3] = { -1, -1, -1 }
    ;

    new const
        count = await_arr(cells) CurrentAsyncTask()
    ;

    Test_Log(count);
    Test_Log(cells[0]);
    Test_Log(cells[1]);
    Test_Log(cells[2]);
}

WaitsIntoGlobal() {
    Test_Log(await_arr(gGlobal)<Vehicle:7> CurrentAsyncTask());
}

WaitsForArgument() {
    new
        text[10]
    ;

    Test_Log(await_str(text)<Vehicle:8> FetchLater());
    ASSERT_SAME(text, "argument");
    Test_Log(1);
}

async AsyncTask:FetchName(id) {
    await After(0);

    new
        text[12]
    ;

    format(text, sizeof (text), "Name_%i", id);

    return async_string text;
}

async AsyncTask:FetchCells() {
    new const
        values[3] = { 7, 8, 9 }
    ;

    return async_array values;
}

async AsyncTask:FetchDeep() {
    new
        inner[12]
    ;

    await_str(inner) FetchName(5);

    return async_string inner;
}

async AsyncTask:FetchCount() {
    return async 3;
}

WaitsForAsyncName() {
    new
        name[12],
        deep[12]
    ;

    Test_Log(await_str(name) FetchName(42));
    ASSERT_SAME(name, "Name_42");
    Test_Log(await_str(deep) FetchDeep());
    ASSERT_SAME(deep, "Name_5");
    Test_Log(1);
}

test StringSetAndRead() {
    new const
        AsyncTask:asyncTask = AsyncTask_New()
    ;

    new
        text[16]
    ;

    ASSERT(AsyncTask_SetResultString(asyncTask, "hello"));
    ASSERT_EQ(AsyncTask_Result(asyncTask), 'h');
    ASSERT_EQ(AsyncTask_GetResultString(asyncTask, text), 5);
    ASSERT_SAME(text, "hello");
    ASSERT_EQ(AsyncTask_GetResultArray(asyncTask, text, 3), 2);
    ASSERT_SAME(text, "he");
    ASSERT_FALSE(AsyncTask_SetResultString(asyncTask, "again"));
    ASSERT(AsyncTask_Delete(asyncTask));
}

test ArraySetAndRead() {
    new const
        AsyncTask:asyncTask = AsyncTask_New(),
        Float:values[3]     = { 1.5, 2.5, 3.5 }
    ;

    new
        Float:read[3]
    ;

    ASSERT(AsyncTask_SetResultArray(asyncTask, values));
    ASSERT_EQ(AsyncTask_GetResultArray(asyncTask, read), 3);
    ASSERT_NEAR(read[2], 3.5, 0.001);
    ASSERT(AsyncTask_Delete(asyncTask));
}

test StringIntoMovedFrame() {
    gAsyncTask = AsyncTask_New(true);
    WaitsForString();
    ASSERT_EQ(AsyncTask_Waiting(), 1);
    ResumeDeepString("truncated text");
    ASSERT_LOG({'t', 7, 't', 't', EOS, 33});
    ASSERT_EQ(AsyncTask_Count(), 0);
}

test ArrayIntoMovedFrame() {
    new const
        values[2] = { 5, 6 }
    ;

    gAsyncTask = AsyncTask_New(true);
    WaitsForArray();
    ResumeDeepArray(values);
    ASSERT_LOG({5, 5, 6, -1});
    ASSERT_EQ(AsyncTask_Count(), 0);
}

test ArrayIntoGlobalWithOwner() {
    new const
        values[5] = { 1, 2, 3, 4, 5 }
    ;

    gAsyncTask = AsyncTask_New(true);
    WaitsIntoGlobal();
    ResumeDeepArray(values);
    ASSERT_LOG({1});
    ASSERT_EQ(gGlobal[0], 1);
    ASSERT_EQ(gGlobal[3], 4);
}

test ArgumentOfAFunction() {
    WaitsForArgument();
    ResumeDeepString("argument");
    ASSERT_LOG({'a', 1});
    ASSERT_EQ(AsyncTask_Count(), 0);
}

test AsyncFunctionsGiveArrays() {
    Test_Async(2000);
    WaitsForAsyncName();
    SetTimer("@AsyncNameCheck", 100, false);
}

forward @AsyncNameCheck();
public @AsyncNameCheck() {
    ASSERT_LOG({'N', 'N', 1});

    new
        cells[3],
        text[4] = "abc"
    ;

    ASSERT_EQ(await_arr(cells) FetchCells(), 7);
    ASSERT_EQ(cells[2], 9);
    ASSERT_EQ(await_str(text) FetchCount(), 3);
    ASSERT_SAME(text, "abc");
    ASSERT_EQ(AsyncTask_Count(), 0);
    Test_Done();
}

test StringAtOnce() {
    new
        text[8]
    ;

    gAsyncTask = AsyncTask_New(true);
    AsyncTask_SetResultString(gAsyncTask, "done");
    ASSERT_EQ(AsyncTask_AwaitString(gAsyncTask, text), 'd');
    ASSERT_SAME(text, "done");
    ASSERT_EQ(AsyncTask_Count(), 0);
}

test TheTaskKnowsTheKind() {
    new const
        AsyncTask:text = AsyncTask_New(),
        AsyncTask:cells = AsyncTask_New(),
        values[3] = { 'a', 'b', 'c' }
    ;

    new
        read[3] = { -1, -1, -1 },
        name[8]
    ;

    AsyncTask_SetResultString(text, "hi");
    AsyncTask_SetResultArray(cells, values);
    ASSERT_EQ(AsyncTask_AwaitArray(text, read), 'h');
    ASSERT_EQ(read[0], 'h');
    ASSERT_EQ(read[2], EOS);
    ASSERT_EQ(AsyncTask_AwaitString(cells, name), 'a');
    ASSERT_EQ(name[2], 'c');
    AsyncTask_Delete(text);
    AsyncTask_Delete(cells);
    ASSERT_EQ(AsyncTask_Count(), 0);
}

test PoolLimits() {
    new
        AsyncTask:asyncTasks[5]
    ;

    for (new i; i != 5; ++i) {
        asyncTasks[i] = AsyncTask_New();
    }

    for (new i; i != 4; ++i) {
        ASSERT(AsyncTask_SetResultString(asyncTasks[i], "x"));
    }

    ASSERT_FALSE(AsyncTask_SetResultString(asyncTasks[4], "x"));
    ASSERT_FALSE(AsyncTask_IsDone(asyncTasks[4]));
    ASSERT_FALSE(AsyncTask_SetResultString(asyncTasks[4], "0123456789abcdefg"));
    AsyncTask_Delete(asyncTasks[0]);
    ASSERT(AsyncTask_SetResultString(asyncTasks[4], "y"));

    for (new i; i != 5; ++i) {
        AsyncTask_Delete(asyncTasks[i]);
    }

    ASSERT_EQ(AsyncTask_Count(), 0);
}

test NothingLeaks() {
    ASSERT_EQ(AsyncTask_Waiting(), 0);
    ASSERT_EQ(AsyncTask_Count(), 0);
}

main() {
}
