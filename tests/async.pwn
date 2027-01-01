#define SSI_TESTS
#define SSI_TEST_EXIT

#include <open.mp>
#include <SSI\async>
#include <SSI\test>
#include <SSI\hooks>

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
    AsyncTask:gAsyncTasks[3] = { INVALID_ASYNC_TASK, ... },
    gSleepStart,
    gTicks,
    gTicksAtStart,
    gTickTimer
;

event OnAsyncProbe(value);

AsyncTask:DoneAsyncTask(value) {
    new const
        AsyncTask:asyncTask = AsyncTask_New()
    ;

    AsyncTask_SetResult(asyncTask, value);

    return asyncTask;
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
        result = AsyncTask_Await(gAsyncTask)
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
    Test_Log(AsyncTask_Await(gAsyncTask));

    return 5;
}

Yielding() {
    AsyncTask_Yield(17);
    AsyncTask_Await(gAsyncTask);
    Test_Log(4);
}

bool:YieldingTrue() {
    AsyncTask_Yield(true);
    AsyncTask_Await(gAsyncTask);

    return false;
}

YieldThenDone() {
    new const
        AsyncTask:asyncTask = AsyncTask_New(true)
    ;

    AsyncTask_SetResult(asyncTask, 3);
    AsyncTask_Yield(17);

    return AsyncTask_Await(asyncTask);
}

static
    gStored[2]
;

AsyncTask:FreshAsyncTask() {
    return gAsyncTask = AsyncTask_New(true);
}

StoresIntoArrays() {
    new
        cells[4] = { 0, 0, 5, 0 },
        text[4 char],
        i = 1
    ;

    cells[3] = AsyncTask_Await(FreshAsyncTask());
    cells[2] += AsyncTask_Await(FreshAsyncTask());
    cells[i] = AsyncTask_Await(FreshAsyncTask());
    text{2} = AsyncTask_Await(FreshAsyncTask());
    gStored[1] = AsyncTask_Await(FreshAsyncTask());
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
    AsyncTask_SetResult(gAsyncTask, pad[47]);
}

TwoAwaits() {
    Test_Log(1);
    Test_Log(10 + AsyncTask_Await(gAsyncTask));
    Test_Log(20 + AsyncTask_Await(gSecond));
}

Waiter(id) {
    Test_Log(AsyncTask_Await(gAsyncTask) + id);
}

Loop() {
    new
        total
    ;

    for (new i; i != sizeof (gAsyncTasks); ++i) {
        total += AsyncTask_Await(gAsyncTasks[i]);
        Test_Log(total);
    }
}

Inner() {
    Test_Log(2);
    Test_Log(AsyncTask_Await(gSecond));
}

Outer() {
    Test_Log(1);
    AsyncTask_Await(gAsyncTask);
    Inner();
    Test_Log(3);
}

Releaser() {
    AsyncTask_Await(gAsyncTask);
    Test_Log(1);
    AsyncTask_SetResult(gSecond, 2);
    Test_Log(3);
}

Released() {
    Test_Log(AsyncTask_Await(gSecond));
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
    Test_Log(AsyncTask_Await(gAsyncTask) + value);

    return 1;
}

hook OnAsyncProbe(value) {
    Test_Log(1);
    Test_Log(AsyncTask_Await(gAsyncTask) + value);

    return 0;
}

hook OnAsyncProbe@1(value) {
    Test_Log(2);

    return 0;
}

test AwaitsAndGoesOn() {
    gAsyncTask = AsyncTask_New();
    ASSERT_EQ(KeepsItsFrame(7, 2.5), 0);
    Test_Log(2);
    ASSERT_EQ(AsyncTask_Waiting(), 1);
    ASSERT(AsyncTask_SetResult(gAsyncTask, 42));
    ASSERT_EQ(AsyncTask_Waiting(), 0);
    ASSERT_LOG({1, 2, 3});
    ASSERT(AsyncTask_Delete(gAsyncTask));
}

test DoneTaskDoesNotWait() {
    gAsyncTask = AsyncTask_New();
    AsyncTask_SetResult(gAsyncTask, 8);
    ASSERT_EQ(Immediate(), 5);
    ASSERT_LOG({1, 8});
    ASSERT_FALSE(AsyncTask_SetResult(gAsyncTask, 9));
    ASSERT_EQ(AsyncTask_Result(gAsyncTask), 8);
    AsyncTask_Delete(gAsyncTask);
}

test AwaitTakesACall() {
    new const
        value = await DoneAsyncTask(9)
    ;

    ASSERT_EQ(value, 9);
}

test YieldIsReturned() {
    gAsyncTask = AsyncTask_New();
    ASSERT_EQ(Yielding(), 17);
    AsyncTask_SetResult(gAsyncTask, 0);
    ASSERT_LOG({4});
    AsyncTask_Delete(gAsyncTask);
}

test YieldTakesABool() {
    gAsyncTask = AsyncTask_New();
    ASSERT(YieldingTrue());
    AsyncTask_SetResult(gAsyncTask, 0);
    AsyncTask_Delete(gAsyncTask);
}

test DoneAwaitForgetsTheYield() {
    ASSERT_EQ(YieldThenDone(), 3);
    gAsyncTask = AsyncTask_New();
    ASSERT_EQ(Immediate(), 0);
    AsyncTask_SetResult(gAsyncTask, 1);
    AsyncTask_Delete(gAsyncTask);
}

test AwaitStoresIntoElements() {
    StoresIntoArrays();

    for (new value = 10; value != 15; ++value) {
        ResumeDeep(value);
    }

    ASSERT_LOG({10, 16, 12, 13, 14});
    ASSERT_EQ(AsyncTask_Waiting(), 0);
}

test TwoAwaitsInARow() {
    gAsyncTask = AsyncTask_New();
    gSecond = AsyncTask_New();
    TwoAwaits();
    AsyncTask_SetResult(gAsyncTask, 1);
    ASSERT_EQ(AsyncTask_Waiting(), 1);
    AsyncTask_SetResult(gSecond, 2);
    ASSERT_LOG({1, 11, 22});
    AsyncTask_Delete(gAsyncTask);
    AsyncTask_Delete(gSecond);
}

test ManyWaitersInOrder() {
    gAsyncTask = AsyncTask_New();
    Waiter(100);
    Waiter(200);
    Waiter(300);
    ASSERT_EQ(AsyncTask_Waiting(), 3);
    AsyncTask_SetResult(gAsyncTask, 5);
    ASSERT_LOG({105, 205, 305});
    AsyncTask_Delete(gAsyncTask);
}

test AwaitInALoop() {
    for (new i; i != sizeof (gAsyncTasks); ++i) {
        gAsyncTasks[i] = AsyncTask_New();
    }

    Loop();

    for (new i; i != sizeof (gAsyncTasks); ++i) {
        AsyncTask_SetResult(gAsyncTasks[i], (i + 1) * 10);
    }

    ASSERT_LOG({10, 30, 60});

    for (new i; i != sizeof (gAsyncTasks); ++i) {
        AsyncTask_Delete(gAsyncTasks[i]);
    }
}

test DeleteDropsWaiters() {
    gAsyncTask = AsyncTask_New();
    Waiter(1);
    Waiter(2);
    ASSERT_EQ(AsyncTask_Waiting(), 2);
    ASSERT(AsyncTask_Delete(gAsyncTask));
    ASSERT_EQ(AsyncTask_Waiting(), 0);
    ASSERT_FALSE(AsyncTask_SetResult(gAsyncTask, 1));
    ASSERT_FALSE(AsyncTask_IsValid(gAsyncTask));
}

test NestedFunctionsWaitAlone() {
    gAsyncTask = AsyncTask_New();
    gSecond = AsyncTask_New();
    Outer();
    AsyncTask_SetResult(gAsyncTask, 0);
    AsyncTask_SetResult(gSecond, 9);
    ASSERT_LOG({1, 2, 3, 9});
    AsyncTask_Delete(gAsyncTask);
    AsyncTask_Delete(gSecond);
}

test ResumeInsideResume() {
    gAsyncTask = AsyncTask_New();
    gSecond = AsyncTask_New();
    Releaser();
    Released();
    AsyncTask_SetResult(gAsyncTask, 0);
    ASSERT_LOG({1, 2, 3});
    AsyncTask_Delete(gAsyncTask);
    AsyncTask_Delete(gSecond);
}

test AwaitInAHook() {
    gAsyncTask = AsyncTask_New();
    call OnAsyncProbe(40);
    AsyncTask_SetResult(gAsyncTask, 2);
    ASSERT_LOG({1, 2, 42});
    AsyncTask_Delete(gAsyncTask);
}

test AwaitInAPublic() {
    gAsyncTask = AsyncTask_New();
    CallLocalFunction("@AsyncPublic", "i", 3);
    AsyncTask_SetResult(gAsyncTask, 4);
    ASSERT_LOG({3, 7});
    AsyncTask_Delete(gAsyncTask);
}

test WaitsSomeTime() {
    Test_Async(2000);
    gSleepStart = GetTickCount();
    Sleeper();
}

test OnceTaskDeletesItself() {
    gAsyncTask = AsyncTask_New(true);
    Waiter(1);
    AsyncTask_SetResult(gAsyncTask, 1);
    ASSERT_LOG({2});
    ASSERT_FALSE(AsyncTask_IsValid(gAsyncTask));
}

test OnceTaskDoneBeforeAwait() {
    gAsyncTask = AsyncTask_New(true);
    AsyncTask_SetResult(gAsyncTask, 4);
    ASSERT(AsyncTask_IsValid(gAsyncTask));
    ASSERT_EQ(AsyncTask_Await(gAsyncTask), 4);
    ASSERT_FALSE(AsyncTask_IsValid(gAsyncTask));
}

test ServerGoesOnWhileWaiting() {
    Test_Async(3000);
    gTickTimer = SetTimer("@Tick", 10, true);
    ServerGoesOn();
}

test OldTicketsStayInvalid() {
    new const
        AsyncTask:first = AsyncTask_New()
    ;

    ASSERT(AsyncTask_IsValid(first));
    ASSERT(AsyncTask_Delete(first));
    ASSERT_FALSE(AsyncTask_IsValid(first));

    new const
        AsyncTask:second = AsyncTask_New()
    ;

    ASSERT_NE(second, first);
    ASSERT(AsyncTask_IsValid(second));
    ASSERT_FALSE(AsyncTask_IsValid(first));
    ASSERT_FALSE(AsyncTask_SetResult(first, 1));
    ASSERT_FALSE(AsyncTask_Delete(first));
    ASSERT_FALSE(AsyncTask_IsValid(AsyncTask:0));
    ASSERT_FALSE(AsyncTask_IsValid(AsyncTask:5));
    ASSERT_FALSE(AsyncTask_IsValid(INVALID_ASYNC_TASK));
    ASSERT(AsyncTask_Delete(second));
}

test NothingLeaks() {
    ASSERT_EQ(AsyncTask_Waiting(), 0);
    ASSERT_EQ(AsyncTask_Count(), 1);
}

main() {
}
