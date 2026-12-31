#define SSI_TESTS
#define SSI_TEST_EXIT
#define SSI_ASYNC_ARRAYS (4)
#define SSI_ASYNC_ARRAY_CELLS (16)

#include <open.mp>
#include <SSI\async>
#include <SSI\test>

/**
 * Array and string results: set and read, await_str and await_arr into locals
 * after the frame moved, into a global, with an owner, from async functions,
 * nested and at once, the kind kept by the task, and the limits of the pool.
 */

static
    Task:gTask = INVALID_TASK,
    gGlobal[4]
;

Task:CurrentTask() {
    return gTask;
}

Task:FetchLater() {
    gTask = Task_New(true);

    return gTask;
}

ResumeDeepString(const text[]) {
    new
        pad[40]
    ;

    pad[39] = 1;
    Task_SetResultString(gTask, text);
}

ResumeDeepArray(const cells[], size = sizeof (cells)) {
    new
        pad[40]
    ;

    pad[39] = 1;
    Task_SetResultArray(gTask, cells, size);
}

WaitsForString() {
    new
        before = 11,
        name[8],
        after = 22
    ;

    new const
        length = Task_AwaitString(gTask, name)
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
        count = await_arr(cells) CurrentTask()
    ;

    Test_Log(count);
    Test_Log(cells[0]);
    Test_Log(cells[1]);
    Test_Log(cells[2]);
}

WaitsIntoGlobal() {
    Test_Log(await_arr(gGlobal)<Vehicle:7> CurrentTask());
}

WaitsForArgument() {
    new
        text[10]
    ;

    Test_Log(await_str(text)<Vehicle:8> FetchLater());
    ASSERT_SAME(text, "argument");
    Test_Log(1);
}

async Task:FetchName(id) {
    await Task_Ms(0);

    new
        text[12]
    ;

    format(text, sizeof (text), "Name_%i", id);

    return async_string text;
}

async Task:FetchCells() {
    new const
        values[3] = { 7, 8, 9 }
    ;

    return async_array values;
}

async Task:FetchDeep() {
    new
        inner[12]
    ;

    await_str(inner) FetchName(5);

    return async_string inner;
}

async Task:FetchCount() {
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
        Task:task = Task_New()
    ;

    new
        text[16]
    ;

    ASSERT(Task_SetResultString(task, "hello"));
    ASSERT_EQ(Task_Result(task), 'h');
    ASSERT_EQ(Task_GetResultString(task, text), 5);
    ASSERT_SAME(text, "hello");
    ASSERT_EQ(Task_GetResultArray(task, text, 3), 2);
    ASSERT_SAME(text, "he");
    ASSERT_FALSE(Task_SetResultString(task, "again"));
    ASSERT(Task_Delete(task));
}

test ArraySetAndRead() {
    new const
        Task:task = Task_New(),
        Float:values[3] = { 1.5, 2.5, 3.5 }
    ;

    new
        Float:read[3]
    ;

    ASSERT(Task_SetResultArray(task, values));
    ASSERT_EQ(Task_GetResultArray(task, read), 3);
    ASSERT_NEAR(read[2], 3.5, 0.001);
    ASSERT(Task_Delete(task));
}

test StringIntoMovedFrame() {
    gTask = Task_New(true);
    WaitsForString();
    ASSERT_EQ(Task_Waiting(), 1);
    ResumeDeepString("truncated text");
    ASSERT_LOG({'t', 7, 't', 't', EOS, 33});
    ASSERT_EQ(Task_Count(), 0);
}

test ArrayIntoMovedFrame() {
    new const
        values[2] = { 5, 6 }
    ;

    gTask = Task_New(true);
    WaitsForArray();
    ResumeDeepArray(values);
    ASSERT_LOG({5, 5, 6, -1});
    ASSERT_EQ(Task_Count(), 0);
}

test ArrayIntoGlobalWithOwner() {
    new const
        values[5] = { 1, 2, 3, 4, 5 }
    ;

    gTask = Task_New(true);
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
    ASSERT_EQ(Task_Count(), 0);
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
    ASSERT_EQ(Task_Count(), 0);
    Test_Done();
}

test StringAtOnce() {
    new
        text[8]
    ;

    gTask = Task_New(true);
    Task_SetResultString(gTask, "done");
    ASSERT_EQ(Task_AwaitString(gTask, text), 'd');
    ASSERT_SAME(text, "done");
    ASSERT_EQ(Task_Count(), 0);
}

test TheTaskKnowsTheKind() {
    new const
        Task:text = Task_New(),
        Task:cells = Task_New(),
        values[3] = { 'a', 'b', 'c' }
    ;

    new
        read[3] = { -1, -1, -1 },
        name[8]
    ;

    Task_SetResultString(text, "hi");
    Task_SetResultArray(cells, values);
    ASSERT_EQ(Task_AwaitArray(text, read), 'h');
    ASSERT_EQ(read[0], 'h');
    ASSERT_EQ(read[2], EOS);
    ASSERT_EQ(Task_AwaitString(cells, name), 'a');
    ASSERT_EQ(name[2], 'c');
    Task_Delete(text);
    Task_Delete(cells);
    ASSERT_EQ(Task_Count(), 0);
}

test PoolLimits() {
    new
        Task:tasks[5]
    ;

    for (new i; i != 5; ++i) {
        tasks[i] = Task_New();
    }

    for (new i; i != 4; ++i) {
        ASSERT(Task_SetResultString(tasks[i], "x"));
    }

    ASSERT_FALSE(Task_SetResultString(tasks[4], "x"));
    ASSERT_FALSE(Task_IsDone(tasks[4]));
    ASSERT_FALSE(Task_SetResultString(tasks[4], "0123456789abcdefg"));
    Task_Delete(tasks[0]);
    ASSERT(Task_SetResultString(tasks[4], "y"));

    for (new i; i != 5; ++i) {
        Task_Delete(tasks[i]);
    }

    ASSERT_EQ(Task_Count(), 0);
}

test NothingLeaks() {
    ASSERT_EQ(Task_Waiting(), 0);
    ASSERT_EQ(Task_Count(), 0);
}

main() {
}
