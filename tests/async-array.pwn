#define SSI_TESTS
#define SSI_TEST_EXIT
#define SSI_ASYNC_ARRAYS (4)
#define SSI_ASYNC_ARRAY_CELLS (16)

#include <open.mp>
#include <SSI\async>
#include <SSI\test>

forward @After(Promise:promise);
public @After(Promise:promise) {
    Promise_SetResult(promise, 0);
}

Promise:After(interval) {
    new const
        Promise:promise = Promise_New(true)
    ;

    SetTimerEx("@After", interval, false, "i", _:promise);

    return promise;
}

/**
 * Array and string results: set and read, await_str and await_arr into locals
 * after the frame moved, into a global, with an owner, from async functions,
 * nested and at once, the kind kept by the promise, and the limits of the pool.
 */

static
    Promise:gPromise = INVALID_PROMISE,
    gGlobal[4]
;

Promise:CurrentPromise() {
    return gPromise;
}

Promise:FetchLater() {
    gPromise = Promise_New(true);

    return gPromise;
}

ResumeDeepString(const text[]) {
    new
        pad[40]
    ;

    pad[39] = 1;
    Promise_SetResultString(gPromise, text);
}

ResumeDeepArray(const cells[], size = sizeof (cells)) {
    new
        pad[40]
    ;

    pad[39] = 1;
    Promise_SetResultArray(gPromise, cells, size);
}

WaitsForString() {
    new
        before = 11,
        name[8],
        after = 22
    ;

    new const
        length = Promise_AwaitString(gPromise, name)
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
        count = await_arr(cells) CurrentPromise()
    ;

    Test_Log(count);
    Test_Log(cells[0]);
    Test_Log(cells[1]);
    Test_Log(cells[2]);
}

WaitsIntoGlobal() {
    Test_Log(await_arr(gGlobal)<Vehicle:7> CurrentPromise());
}

WaitsForArgument() {
    new
        text[10]
    ;

    Test_Log(await_str(text)<Vehicle:8> FetchLater());
    ASSERT_SAME(text, "argument");
    Test_Log(1);
}

async Promise:FetchName(id) {
    await After(0);

    new
        text[12]
    ;

    format(text, sizeof (text), "Name_%i", id);

    return async_string text;
}

async Promise:FetchCells() {
    new const
        values[3] = { 7, 8, 9 }
    ;

    return async_array values;
}

async Promise:FetchDeep() {
    new
        inner[12]
    ;

    await_str(inner) FetchName(5);

    return async_string inner;
}

async Promise:FetchCount() {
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
        Promise:promise = Promise_New()
    ;

    new
        text[16]
    ;

    ASSERT(Promise_SetResultString(promise, "hello"));
    ASSERT_EQ(Promise_Result(promise), 'h');
    ASSERT_EQ(Promise_GetResultString(promise, text), 5);
    ASSERT_SAME(text, "hello");
    ASSERT_EQ(Promise_GetResultArray(promise, text, 3), 2);
    ASSERT_SAME(text, "he");
    ASSERT_FALSE(Promise_SetResultString(promise, "again"));
    ASSERT(Promise_Delete(promise));
}

test ArraySetAndRead() {
    new const
        Promise:promise = Promise_New(),
        Float:values[3] = { 1.5, 2.5, 3.5 }
    ;

    new
        Float:read[3]
    ;

    ASSERT(Promise_SetResultArray(promise, values));
    ASSERT_EQ(Promise_GetResultArray(promise, read), 3);
    ASSERT_NEAR(read[2], 3.5, 0.001);
    ASSERT(Promise_Delete(promise));
}

test StringIntoMovedFrame() {
    gPromise = Promise_New(true);
    WaitsForString();
    ASSERT_EQ(Promise_Waiting(), 1);
    ResumeDeepString("truncated text");
    ASSERT_LOG({'t', 7, 't', 't', EOS, 33});
    ASSERT_EQ(Promise_Count(), 0);
}

test ArrayIntoMovedFrame() {
    new const
        values[2] = { 5, 6 }
    ;

    gPromise = Promise_New(true);
    WaitsForArray();
    ResumeDeepArray(values);
    ASSERT_LOG({5, 5, 6, -1});
    ASSERT_EQ(Promise_Count(), 0);
}

test ArrayIntoGlobalWithOwner() {
    new const
        values[5] = { 1, 2, 3, 4, 5 }
    ;

    gPromise = Promise_New(true);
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
    ASSERT_EQ(Promise_Count(), 0);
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
    ASSERT_EQ(Promise_Count(), 0);
    Test_Done();
}

test StringAtOnce() {
    new
        text[8]
    ;

    gPromise = Promise_New(true);
    Promise_SetResultString(gPromise, "done");
    ASSERT_EQ(Promise_AwaitString(gPromise, text), 'd');
    ASSERT_SAME(text, "done");
    ASSERT_EQ(Promise_Count(), 0);
}

test ThePromiseKnowsTheKind() {
    new const
        Promise:text = Promise_New(),
        Promise:cells = Promise_New(),
        values[3] = { 'a', 'b', 'c' }
    ;

    new
        read[3] = { -1, -1, -1 },
        name[8]
    ;

    Promise_SetResultString(text, "hi");
    Promise_SetResultArray(cells, values);
    ASSERT_EQ(Promise_AwaitArray(text, read), 'h');
    ASSERT_EQ(read[0], 'h');
    ASSERT_EQ(read[2], EOS);
    ASSERT_EQ(Promise_AwaitString(cells, name), 'a');
    ASSERT_EQ(name[2], 'c');
    Promise_Delete(text);
    Promise_Delete(cells);
    ASSERT_EQ(Promise_Count(), 0);
}

test PoolLimits() {
    new
        Promise:promises[5]
    ;

    for (new i; i != 5; ++i) {
        promises[i] = Promise_New();
    }

    for (new i; i != 4; ++i) {
        ASSERT(Promise_SetResultString(promises[i], "x"));
    }

    ASSERT_FALSE(Promise_SetResultString(promises[4], "x"));
    ASSERT_FALSE(Promise_IsDone(promises[4]));
    ASSERT_FALSE(Promise_SetResultString(promises[4], "0123456789abcdefg"));
    Promise_Delete(promises[0]);
    ASSERT(Promise_SetResultString(promises[4], "y"));

    for (new i; i != 5; ++i) {
        Promise_Delete(promises[i]);
    }

    ASSERT_EQ(Promise_Count(), 0);
}

test NothingLeaks() {
    ASSERT_EQ(Promise_Waiting(), 0);
    ASSERT_EQ(Promise_Count(), 0);
}

main() {
}
