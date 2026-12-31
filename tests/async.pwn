#define SSI_TESTS
#define SSI_TEST_EXIT

#include <open.mp>
#include <SSI\async>
#include <SSI\test>
#include <SSI\hooks>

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
    Promise:gPromises[3] = { INVALID_PROMISE, ... },
    gSleepStart,
    gTicks,
    gTicksAtStart,
    gTickTimer
;

event OnAsyncProbe(value);

Promise:DonePromise(value) {
    new const
        Promise:promise = Promise_New()
    ;

    Promise_SetResult(promise, value);

    return promise;
}

KeepsItsFrame(first, Float:second) {
    new
        number = first * 10,
        Float:half = second / 2.0,
        cells[8],
        text[16] = "before"
    ;

    for (new i; i != sizeof (cells); ++i) {
        cells[i] = i * first;
    }

    Test_Log(1);

    new const
        result = Promise_Await(gPromise)
    ;

    Test_Log(3);
    ASSERT_EQ(result, 42);
    ASSERT_EQ(first, 7);
    ASSERT_EQ(second, 2.5);
    ASSERT_EQ(number, 70);
    ASSERT_EQ(half, 1.25);
    ASSERT_SAME(text, "before");

    for (new i; i != sizeof (cells); ++i) {
        ASSERT_EQ(cells[i], i * 7);
    }

    return 99;
}

Immediate() {
    Test_Log(1);
    Test_Log(Promise_Await(gPromise));

    return 5;
}

Yielding() {
    Promise_Yield(17);
    Promise_Await(gPromise);
    Test_Log(4);
}

bool:YieldingTrue() {
    Promise_Yield(true);
    Promise_Await(gPromise);

    return false;
}

YieldThenDone() {
    new const
        Promise:promise = Promise_New(true)
    ;

    Promise_SetResult(promise, 3);
    Promise_Yield(17);

    return Promise_Await(promise);
}

static
    gStored[2]
;

Promise:FreshPromise() {
    return gPromise = Promise_New(true);
}

StoresIntoArrays() {
    new
        cells[4] = { 0, 0, 5, 0 },
        text[4 char],
        i = 1
    ;

    cells[3] = Promise_Await(FreshPromise());
    cells[2] += Promise_Await(FreshPromise());
    cells[i] = Promise_Await(FreshPromise());
    text{2} = Promise_Await(FreshPromise());
    gStored[1] = Promise_Await(FreshPromise());
    Test_Log(cells[3]);
    Test_Log(cells[2]);
    Test_Log(cells[1]);
    Test_Log(text{2});
    Test_Log(gStored[1]);
}

ResumeDeep(value) {
    new
        pad[48]
    ;

    pad[47] = value;
    Promise_SetResult(gPromise, pad[47]);
}

TwoAwaits() {
    Test_Log(1);
    Test_Log(10 + Promise_Await(gPromise));
    Test_Log(20 + Promise_Await(gSecond));
}

Waiter(id) {
    Test_Log(Promise_Await(gPromise) + id);
}

Loop() {
    new
        total
    ;

    for (new i; i != sizeof (gPromises); ++i) {
        total += Promise_Await(gPromises[i]);
        Test_Log(total);
    }
}

Inner() {
    Test_Log(2);
    Test_Log(Promise_Await(gSecond));
}

Outer() {
    Test_Log(1);
    Promise_Await(gPromise);
    Inner();
    Test_Log(3);
}

Releaser() {
    Promise_Await(gPromise);
    Test_Log(1);
    Promise_SetResult(gSecond, 2);
    Test_Log(3);
}

Released() {
    Test_Log(Promise_Await(gSecond));
}

Sleeper() {
    await After(100);
    ASSERT_GE(GetTickCount() - gSleepStart, 90);
    Test_Done();
}

forward @Tick();
public @Tick() {
    ++gTicks;

    return 1;
}

ServerGoesOn() {
    gTicksAtStart = gTicks;
    await After(500);
    KillTimer(gTickTimer);
    printf("[async] %i ticks of 10 ms while a function waited 500 ms", gTicks - gTicksAtStart);
    Test_Log(gTicks - gTicksAtStart >= 20);
    ASSERT_GE(gTicks - gTicksAtStart, 20);
    Test_Done();
}

forward @AsyncPublic(value);
public @AsyncPublic(value) {
    Test_Log(value);
    Test_Log(Promise_Await(gPromise) + value);

    return 1;
}

hook OnAsyncProbe(value) {
    Test_Log(1);
    Test_Log(Promise_Await(gPromise) + value);

    return 0;
}

hook OnAsyncProbe@1(value) {
    Test_Log(2);

    return 0;
}

test AwaitsAndGoesOn() {
    gPromise = Promise_New();
    ASSERT_EQ(KeepsItsFrame(7, 2.5), 0);
    Test_Log(2);
    ASSERT_EQ(Promise_Waiting(), 1);
    ASSERT(Promise_SetResult(gPromise, 42));
    ASSERT_EQ(Promise_Waiting(), 0);
    ASSERT_LOG({1, 2, 3});
    ASSERT(Promise_Delete(gPromise));
}

test DonePromiseDoesNotWait() {
    gPromise = Promise_New();
    Promise_SetResult(gPromise, 8);
    ASSERT_EQ(Immediate(), 5);
    ASSERT_LOG({1, 8});
    ASSERT_FALSE(Promise_SetResult(gPromise, 9));
    ASSERT_EQ(Promise_Result(gPromise), 8);
    Promise_Delete(gPromise);
}

test AwaitTakesACall() {
    new const
        value = await DonePromise(9)
    ;

    ASSERT_EQ(value, 9);
}

test YieldIsReturned() {
    gPromise = Promise_New();
    ASSERT_EQ(Yielding(), 17);
    Promise_SetResult(gPromise, 0);
    ASSERT_LOG({4});
    Promise_Delete(gPromise);
}

test YieldTakesABool() {
    gPromise = Promise_New();
    ASSERT(YieldingTrue());
    Promise_SetResult(gPromise, 0);
    Promise_Delete(gPromise);
}

test DoneAwaitForgetsTheYield() {
    ASSERT_EQ(YieldThenDone(), 3);
    gPromise = Promise_New();
    ASSERT_EQ(Immediate(), 0);
    Promise_SetResult(gPromise, 1);
    Promise_Delete(gPromise);
}

test AwaitStoresIntoArrayElements() {
    StoresIntoArrays();

    for (new value = 10; value != 15; ++value) {
        ResumeDeep(value);
    }

    ASSERT_LOG({10, 16, 12, 13, 14});
    ASSERT_EQ(Promise_Waiting(), 0);
}

test TwoAwaitsInARow() {
    gPromise = Promise_New();
    gSecond = Promise_New();
    TwoAwaits();
    Promise_SetResult(gPromise, 1);
    ASSERT_EQ(Promise_Waiting(), 1);
    Promise_SetResult(gSecond, 2);
    ASSERT_LOG({1, 11, 22});
    Promise_Delete(gPromise);
    Promise_Delete(gSecond);
}

test ManyWaitersInOrder() {
    gPromise = Promise_New();
    Waiter(100);
    Waiter(200);
    Waiter(300);
    ASSERT_EQ(Promise_Waiting(), 3);
    Promise_SetResult(gPromise, 5);
    ASSERT_LOG({105, 205, 305});
    Promise_Delete(gPromise);
}

test AwaitInALoop() {
    for (new i; i != sizeof (gPromises); ++i) {
        gPromises[i] = Promise_New();
    }

    Loop();

    for (new i; i != sizeof (gPromises); ++i) {
        Promise_SetResult(gPromises[i], (i + 1) * 10);
    }

    ASSERT_LOG({10, 30, 60});

    for (new i; i != sizeof (gPromises); ++i) {
        Promise_Delete(gPromises[i]);
    }
}

test DeleteDropsWaiters() {
    gPromise = Promise_New();
    Waiter(1);
    Waiter(2);
    ASSERT_EQ(Promise_Waiting(), 2);
    ASSERT(Promise_Delete(gPromise));
    ASSERT_EQ(Promise_Waiting(), 0);
    ASSERT_FALSE(Promise_SetResult(gPromise, 1));
    ASSERT_FALSE(Promise_IsValid(gPromise));
}

test NestedFunctionsWaitAlone() {
    gPromise = Promise_New();
    gSecond = Promise_New();
    Outer();
    Promise_SetResult(gPromise, 0);
    Promise_SetResult(gSecond, 9);
    ASSERT_LOG({1, 2, 3, 9});
    Promise_Delete(gPromise);
    Promise_Delete(gSecond);
}

test ResumeInsideResume() {
    gPromise = Promise_New();
    gSecond = Promise_New();
    Releaser();
    Released();
    Promise_SetResult(gPromise, 0);
    ASSERT_LOG({1, 2, 3});
    Promise_Delete(gPromise);
    Promise_Delete(gSecond);
}

test AwaitInAHook() {
    gPromise = Promise_New();
    call OnAsyncProbe(40);
    Promise_SetResult(gPromise, 2);
    ASSERT_LOG({1, 2, 42});
    Promise_Delete(gPromise);
}

test AwaitInAPublic() {
    gPromise = Promise_New();
    CallLocalFunction("@AsyncPublic", "i", 3);
    Promise_SetResult(gPromise, 4);
    ASSERT_LOG({3, 7});
    Promise_Delete(gPromise);
}

test WaitsSomeTime() {
    Test_Async(2000);
    gSleepStart = GetTickCount();
    Sleeper();
}

test OncePromiseDeletesItself() {
    gPromise = Promise_New(true);
    Waiter(1);
    Promise_SetResult(gPromise, 1);
    ASSERT_LOG({2});
    ASSERT_FALSE(Promise_IsValid(gPromise));
}

test OncePromiseDoneBeforeAwait() {
    gPromise = Promise_New(true);
    Promise_SetResult(gPromise, 4);
    ASSERT(Promise_IsValid(gPromise));
    ASSERT_EQ(Promise_Await(gPromise), 4);
    ASSERT_FALSE(Promise_IsValid(gPromise));
}

test ServerGoesOnWhileWaiting() {
    Test_Async(3000);
    gTickTimer = SetTimer("@Tick", 10, true);
    ServerGoesOn();
}

test OldTicketsStayInvalid() {
    new const
        Promise:first = Promise_New()
    ;

    ASSERT(Promise_IsValid(first));
    ASSERT(Promise_Delete(first));
    ASSERT_FALSE(Promise_IsValid(first));

    new const
        Promise:second = Promise_New()
    ;

    ASSERT_NE(second, first);
    ASSERT(Promise_IsValid(second));
    ASSERT_FALSE(Promise_IsValid(first));
    ASSERT_FALSE(Promise_SetResult(first, 1));
    ASSERT_FALSE(Promise_Delete(first));
    ASSERT_FALSE(Promise_IsValid(Promise:0));
    ASSERT_FALSE(Promise_IsValid(Promise:5));
    ASSERT_FALSE(Promise_IsValid(INVALID_PROMISE));
    ASSERT(Promise_Delete(second));
}

test NothingLeaks() {
    ASSERT_EQ(Promise_Waiting(), 0);
    ASSERT_EQ(Promise_Count(), 1);
}

main() {
}
