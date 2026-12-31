#define SSI_TESTS
#define SSI_TEST_EXIT

#include <open.mp>
#include <SSI\async>
#include <SSI\test>

static
    Task:gTask = INVALID_TASK,
    Task:gSecond = INVALID_TASK,
    Task:gKept = INVALID_TASK,
    gBaseline
;

async Task:Inner(value) {
    new const
        got = await Task_Ms(0) + Task_Await(gTask)
    ;

    return async got + value;
}

async Task:Middle(value) {
    return async await Inner(value) * 10;
}

async Task:Outer(value) {
    return async await Middle(value) + 1;
}

async Task:Quick(value) {
    return async value * 2;
}

async Task:NoReturn() {
    Task_Await(gTask);
    Test_Log(1);
}

async Task:Empty() {
}

async Task:TwoWaits(first, second) {
    new
        cells[4] = { 1, 2, 3, 4 }
    ;

    new const
        a = Task_Await(gTask),
        b = Task_Await(gSecond)
    ;

    ASSERT_EQ(first, 7);
    ASSERT_EQ(second, 9);
    ASSERT_EQ(cells[3], 4);

    return async a + b + first + second;
}

Waiter() {
    Test_Log(await Outer(2));
}

WaitNoReturn() {
    Test_Log(await NoReturn());
}

WaitTwo() {
    Test_Log(await TwoWaits(7, 9));
}

test GivesItsTaskAtTheFirstWait() {
    gTask = Task_New();

    new const
        Task:call = TwoWaits(7, 9)
    ;

    ASSERT(Task_IsValid(call));
    ASSERT_FALSE(Task_IsDone(call));
    Task_Delete(call);
    Task_Delete(gTask);
}

test ChainOfAsyncFunctions() {
    gTask = Task_New();
    Waiter();
    ASSERT_EQ(Task_Waiting(), 4);
}

test ChainGoesOn() {
    Test_Async(2000);
    SetTimer("@ChainGoesOn", 50, false);
}

forward @ChainGoesOn();
public @ChainGoesOn() {
    Task_SetResult(gTask, 3);
    ASSERT_LOG({51});
    Task_Delete(gTask);
    Test_Done();

    return 1;
}

test DoneWithoutWaiting() {
    Test_Log(await Quick(4));
    Test_Log(await Empty());
    ASSERT_LOG({8, 0});
}

test EndGivesZero() {
    gTask = Task_New();
    WaitNoReturn();
    Task_SetResult(gTask, 1);
    ASSERT_LOG({1, 0});
    Task_Delete(gTask);
}

test TwoWaitsKeepTheFrame() {
    gTask = Task_New();
    gSecond = Task_New();
    WaitTwo();
    Task_SetResult(gTask, 100);
    Task_SetResult(gSecond, 1000);
    ASSERT_LOG({1116});
    Task_Delete(gTask);
    Task_Delete(gSecond);
}

test CallsNobodyWaitsForAreSwept() {
    Test_Async(2000);
    gBaseline = Task_Count();
    Quick(1);
    Quick(2);
    gKept = Quick(3);
    Task_Keep(gKept);
    ASSERT_EQ(Task_Count(), gBaseline + 3);
    SetTimer("@AfterSweep", 50, false);
}

forward @AfterSweep();
public @AfterSweep() {
    ASSERT_EQ(Task_Count(), gBaseline + 1);
    ASSERT(Task_IsValid(gKept));
    ASSERT_EQ(Task_Result(gKept), 6);
    Task_Delete(gKept);
    Test_Done();

    return 1;
}

test NothingLeaks() {
    ASSERT_EQ(Task_Waiting(), 0);
    ASSERT_EQ(Task_Count(), 0);
}

main() {
}
