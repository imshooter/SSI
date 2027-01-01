#define SSI_TESTS
#define SSI_TEST_EXIT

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

static
    AsyncTask:gAsyncTask = INVALID_ASYNC_TASK,
    AsyncTask:gSecond = INVALID_ASYNC_TASK,
    AsyncTask:gKept = INVALID_ASYNC_TASK,
    gBaseline
;

async AsyncTask:Inner(value) {
    new const
        got = await After(0) + AsyncTask_Await(gAsyncTask)
    ;

    return async got + value;
}

async AsyncTask:Middle(value) {
    return async await Inner(value) * 10;
}

async AsyncTask:Outer(value) {
    return async await Middle(value) + 1;
}

async AsyncTask:Quick(value) {
    return async value * 2;
}

async AsyncTask:NoReturn() {
    AsyncTask_Await(gAsyncTask);
    Test_Log(1);
}

async AsyncTask:Empty() {
}

async AsyncTask:TwoWaits(first, second) {
    new
        cells[4] = { 1, 2, 3, 4 }
    ;

    new const
        a = AsyncTask_Await(gAsyncTask),
        b = AsyncTask_Await(gSecond)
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

test TaskAtTheFirstWait() {
    gAsyncTask = AsyncTask_New();

    new const
        AsyncTask:call = TwoWaits(7, 9)
    ;

    ASSERT(AsyncTask_IsValid(call));
    ASSERT_FALSE(AsyncTask_IsDone(call));
    AsyncTask_Delete(call);
    AsyncTask_Delete(gAsyncTask);
}

test ChainOfAsyncFunctions() {
    gAsyncTask = AsyncTask_New();
    Waiter();
    ASSERT_EQ(AsyncTask_Waiting(), 4);
}

test ChainGoesOn() {
    Test_Async(2000);
    SetTimer("@ChainGoesOn", 50, false);
}

forward @ChainGoesOn();
public @ChainGoesOn() {
    AsyncTask_SetResult(gAsyncTask, 3);
    ASSERT_LOG({51});
    AsyncTask_Delete(gAsyncTask);
    Test_Done();

    return 1;
}

test DoneWithoutWaiting() {
    Test_Log(await Quick(4));
    Test_Log(await Empty());
    ASSERT_LOG({8, 0});
}

test EndGivesZero() {
    gAsyncTask = AsyncTask_New();
    WaitNoReturn();
    AsyncTask_SetResult(gAsyncTask, 1);
    ASSERT_LOG({1, 0});
    AsyncTask_Delete(gAsyncTask);
}

test TwoWaitsKeepTheFrame() {
    gAsyncTask = AsyncTask_New();
    gSecond = AsyncTask_New();
    WaitTwo();
    AsyncTask_SetResult(gAsyncTask, 100);
    AsyncTask_SetResult(gSecond, 1000);
    ASSERT_LOG({1116});
    AsyncTask_Delete(gAsyncTask);
    AsyncTask_Delete(gSecond);
}

test CallsNobodyWaitsForAreSwept() {
    Test_Async(2000);
    gBaseline = AsyncTask_Count();
    Quick(1);
    Quick(2);
    gKept = Quick(3);
    AsyncTask_Keep(gKept);
    ASSERT_EQ(AsyncTask_Count(), gBaseline + 3);
    SetTimer("@AfterSweep", 50, false);
}

forward @AfterSweep();
public @AfterSweep() {
    ASSERT_EQ(AsyncTask_Count(), gBaseline + 1);
    ASSERT(AsyncTask_IsValid(gKept));
    ASSERT_EQ(AsyncTask_Result(gKept), 6);
    AsyncTask_Delete(gKept);
    Test_Done();

    return 1;
}

test NothingLeaks() {
    ASSERT_EQ(AsyncTask_Waiting(), 0);
    ASSERT_EQ(AsyncTask_Count(), 0);
}

main() {
}
