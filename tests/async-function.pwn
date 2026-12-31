#define SSI_TESTS
#define SSI_TEST_EXIT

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

static
    Promise:gPromise = INVALID_PROMISE,
    Promise:gSecond = INVALID_PROMISE,
    Promise:gKept = INVALID_PROMISE,
    gBaseline
;

async Promise:Inner(value) {
    new const
        got = await After(0) + Promise_Await(gPromise)
    ;

    return async got + value;
}

async Promise:Middle(value) {
    return async await Inner(value) * 10;
}

async Promise:Outer(value) {
    return async await Middle(value) + 1;
}

async Promise:Quick(value) {
    return async value * 2;
}

async Promise:NoReturn() {
    Promise_Await(gPromise);
    Test_Log(1);
}

async Promise:Empty() {
}

async Promise:TwoWaits(first, second) {
    new
        cells[4] = { 1, 2, 3, 4 }
    ;

    new const
        a = Promise_Await(gPromise),
        b = Promise_Await(gSecond)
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

test GivesItsPromiseAtTheFirstWait() {
    gPromise = Promise_New();

    new const
        Promise:call = TwoWaits(7, 9)
    ;

    ASSERT(Promise_IsValid(call));
    ASSERT_FALSE(Promise_IsDone(call));
    Promise_Delete(call);
    Promise_Delete(gPromise);
}

test ChainOfAsyncFunctions() {
    gPromise = Promise_New();
    Waiter();
    ASSERT_EQ(Promise_Waiting(), 4);
}

test ChainGoesOn() {
    Test_Async(2000);
    SetTimer("@ChainGoesOn", 50, false);
}

forward @ChainGoesOn();
public @ChainGoesOn() {
    Promise_SetResult(gPromise, 3);
    ASSERT_LOG({51});
    Promise_Delete(gPromise);
    Test_Done();

    return 1;
}

test DoneWithoutWaiting() {
    Test_Log(await Quick(4));
    Test_Log(await Empty());
    ASSERT_LOG({8, 0});
}

test EndGivesZero() {
    gPromise = Promise_New();
    WaitNoReturn();
    Promise_SetResult(gPromise, 1);
    ASSERT_LOG({1, 0});
    Promise_Delete(gPromise);
}

test TwoWaitsKeepTheFrame() {
    gPromise = Promise_New();
    gSecond = Promise_New();
    WaitTwo();
    Promise_SetResult(gPromise, 100);
    Promise_SetResult(gSecond, 1000);
    ASSERT_LOG({1116});
    Promise_Delete(gPromise);
    Promise_Delete(gSecond);
}

test CallsNobodyWaitsForAreSwept() {
    Test_Async(2000);
    gBaseline = Promise_Count();
    Quick(1);
    Quick(2);
    gKept = Quick(3);
    Promise_Keep(gKept);
    ASSERT_EQ(Promise_Count(), gBaseline + 3);
    SetTimer("@AfterSweep", 50, false);
}

forward @AfterSweep();
public @AfterSweep() {
    ASSERT_EQ(Promise_Count(), gBaseline + 1);
    ASSERT(Promise_IsValid(gKept));
    ASSERT_EQ(Promise_Result(gKept), 6);
    Promise_Delete(gKept);
    Test_Done();

    return 1;
}

test NothingLeaks() {
    ASSERT_EQ(Promise_Waiting(), 0);
    ASSERT_EQ(Promise_Count(), 0);
}

main() {
}
