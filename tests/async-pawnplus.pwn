#define SSI_TESTS
#define SSI_TEST_EXIT

#include <open.mp>
#include <SSI_Extra\async-pawnplus>
#include <SSI\test>
#include <SSI\hooks>

static
    Task:gTask,
    gBaseline,
    gReached
;

Task:Later(value) {
    new const
        Task:task = task_new()
    ;

    task_set_result_ms(task, value, 20);

    return task;
}

Task:Pending() {
    return (gTask = task_new());
}

async AsyncTask:Twice(value) {
    return async 2 * await Later(value);
}

test CellGoesOn() {
    new const
        before = 40
    ;

    Test_Async(2000);

    new const
        result = await Later(2)
    ;

    ASSERT_EQ(result, 2);
    ASSERT_EQ(before, 40);
    Test_Done();
}

test StringGoesOn() {
    new
        name[8] = "before"
    ;

    Test_Async(2000);
    SetTimer("@GiveString", 20, false);

    new const
        first = await_str(name) Pending()
    ;

    ASSERT_SAME(name, "Carl");
    ASSERT_EQ(first, 'C');

    SetTimer("@GiveEmpty", 20, false);
    await_str(name) Pending();
    ASSERT_SAME(name, "");
    Test_Done();
}

forward @GiveString();
public @GiveString() {
    task_set_result_str(gTask, "Carl");
}

forward @GiveEmpty();
public @GiveEmpty() {
    task_set_result_str(gTask, "");
}

test ArrayGoesOn() {
    new
        cells[4]
    ;

    Test_Async(2000);
    SetTimer("@GiveArray", 20, false);

    new const
        first = await_arr(cells) Pending()
    ;

    ASSERT_EQ(first, 11);
    ASSERT_EQ(cells[1], 22);
    ASSERT_EQ(cells[2], 33);
    ASSERT_EQ(cells[3], 0);
    Test_Done();
}

forward @GiveArray();
public @GiveArray() {
    task_set_result_arr(gTask, { 11, 22, 33 });
}

test DoneAlreadyGoesOnAtOnce() {
    new const
        Task:task = task_new()
    ;

    task_keep(task);
    task_set_result(task, 9);

    ASSERT_EQ(AsyncTask_Await(task), 9);
    task_delete(task);
}

test AsyncFunctionWaitsForATask() {
    Test_Async(2000);

    new const
        result = await Twice(21)
    ;

    ASSERT_EQ(result, 42);
    Test_Done();
}

test SeveralTasks() {
    new const
        AsyncTask:first = Later(5),
        AsyncTask:second = Later(6)
    ;

    Test_Async(2000);
    await AsyncTask_All(first, second);
    ASSERT_EQ(AsyncTask_Result(first), 5);
    ASSERT_EQ(AsyncTask_Result(second), 6);
    Test_Done();
}

test PawnPlusStillWaits() {
    Test_Async(2000);
    SetTimer("@PawnPlusWaits", 20, false);
}

forward @PawnPlusWaits();
public @PawnPlusWaits() {
    new const
        before = 40
    ;

    new const
        result = task_await(Later(2))
    ;

    ASSERT_EQ(result + before, 42);
    Test_Done();
}

WaitForPending(playerid) {
    await<playerid> Pending();
    gReached += 1;
}

test FailedTaskGoesNowhere() {
    gReached  = 0;
    gBaseline = AsyncTask_Count();
    WaitForPending(0);
    ASSERT_EQ(AsyncTask_Count(), gBaseline + 1);
    task_set_error(gTask, amx_err_native);
    ASSERT_EQ(AsyncTask_Count(), gBaseline);
    ASSERT_EQ(gReached, 0);
}

test OwnerGoesFirst() {
    new const
        playerid = 0
    ;

    gReached  = 0;
    gBaseline = AsyncTask_Count();
    WaitForPending(playerid);
    AsyncTask_FreeOwned(playerid);
    ASSERT_EQ(AsyncTask_Count(), gBaseline);
    task_set_result(gTask, 1);
    ASSERT_EQ(gReached, 0);
}

test NothingLeaks() {
    ASSERT_EQ(AsyncTask_Waiting(), 0);
}
