#define SSI_TESTS
#define SSI_TEST_EXIT

#include <open.mp>
#include <SSI\async>
#include <SSI\test>
#include <SSI\hooks>

static
    Task:gTask = INVALID_TASK,
    Task:gSecond = INVALID_TASK,
    Task:gTasks[3] = { INVALID_TASK, ... },
    gSleepStart,
    gTicks,
    gTicksAtStart,
    gTickTimer
;

event OnAsyncProbe(value);

Task:DoneTask(value) {
    new const
        Task:task = Task_New()
    ;

    Task_SetResult(task, value);

    return task;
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
        result = Task_Await(gTask)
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
    Test_Log(Task_Await(gTask));

    return 5;
}

Yielding() {
    Task_Yield(17);
    Task_Await(gTask);
    Test_Log(4);
}

bool:YieldingTrue() {
    Task_Yield(true);
    Task_Await(gTask);

    return false;
}

YieldThenDone() {
    new const
        Task:task = Task_New(true)
    ;

    Task_SetResult(task, 3);
    Task_Yield(17);

    return Task_Await(task);
}

static
    gStored[2]
;

Task:FreshTask() {
    return gTask = Task_New(true);
}

StoresIntoArrays() {
    new
        cells[4] = { 0, 0, 5, 0 },
        text[4 char],
        i = 1
    ;

    cells[3] = Task_Await(FreshTask());
    cells[2] += Task_Await(FreshTask());
    cells[i] = Task_Await(FreshTask());
    text{2} = Task_Await(FreshTask());
    gStored[1] = Task_Await(FreshTask());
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
    Task_SetResult(gTask, pad[47]);
}

TwoAwaits() {
    Test_Log(1);
    Test_Log(10 + Task_Await(gTask));
    Test_Log(20 + Task_Await(gSecond));
}

Waiter(id) {
    Test_Log(Task_Await(gTask) + id);
}

Loop() {
    new
        total
    ;

    for (new i; i != sizeof (gTasks); ++i) {
        total += Task_Await(gTasks[i]);
        Test_Log(total);
    }
}

Inner() {
    Test_Log(2);
    Test_Log(Task_Await(gSecond));
}

Outer() {
    Test_Log(1);
    Task_Await(gTask);
    Inner();
    Test_Log(3);
}

Releaser() {
    Task_Await(gTask);
    Test_Log(1);
    Task_SetResult(gSecond, 2);
    Test_Log(3);
}

Released() {
    Test_Log(Task_Await(gSecond));
}

Sleeper() {
    Task_Wait(100);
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
    Task_Wait(500);
    KillTimer(gTickTimer);
    printf("[async] %i ticks of 10 ms while a function waited 500 ms", gTicks - gTicksAtStart);
    Test_Log(gTicks - gTicksAtStart >= 20);
    ASSERT_GE(gTicks - gTicksAtStart, 20);
    Test_Done();
}

forward @AsyncPublic(value);
public @AsyncPublic(value) {
    Test_Log(value);
    Test_Log(Task_Await(gTask) + value);

    return 1;
}

hook OnAsyncProbe(value) {
    Test_Log(1);
    Test_Log(Task_Await(gTask) + value);

    return 0;
}

hook OnAsyncProbe@1(value) {
    Test_Log(2);

    return 0;
}

test AwaitsAndGoesOn() {
    gTask = Task_New();
    ASSERT_EQ(KeepsItsFrame(7, 2.5), 0);
    Test_Log(2);
    ASSERT_EQ(Task_Waiting(), 1);
    ASSERT(Task_SetResult(gTask, 42));
    ASSERT_EQ(Task_Waiting(), 0);
    ASSERT_LOG({1, 2, 3});
    ASSERT(Task_Delete(gTask));
}

test DoneTaskDoesNotWait() {
    gTask = Task_New();
    Task_SetResult(gTask, 8);
    ASSERT_EQ(Immediate(), 5);
    ASSERT_LOG({1, 8});
    ASSERT_FALSE(Task_SetResult(gTask, 9));
    ASSERT_EQ(Task_Result(gTask), 8);
    Task_Delete(gTask);
}

test AwaitTakesACall() {
    new const
        value = await DoneTask(9)
    ;

    ASSERT_EQ(value, 9);
}

test YieldIsReturned() {
    gTask = Task_New();
    ASSERT_EQ(Yielding(), 17);
    Task_SetResult(gTask, 0);
    ASSERT_LOG({4});
    Task_Delete(gTask);
}

test YieldTakesABool() {
    gTask = Task_New();
    ASSERT(YieldingTrue());
    Task_SetResult(gTask, 0);
    Task_Delete(gTask);
}

test DoneAwaitForgetsTheYield() {
    ASSERT_EQ(YieldThenDone(), 3);
    gTask = Task_New();
    ASSERT_EQ(Immediate(), 0);
    Task_SetResult(gTask, 1);
    Task_Delete(gTask);
}

test AwaitStoresIntoArrayElements() {
    StoresIntoArrays();

    for (new value = 10; value != 15; ++value) {
        ResumeDeep(value);
    }

    ASSERT_LOG({10, 16, 12, 13, 14});
    ASSERT_EQ(Task_Waiting(), 0);
}

test TwoAwaitsInARow() {
    gTask = Task_New();
    gSecond = Task_New();
    TwoAwaits();
    Task_SetResult(gTask, 1);
    ASSERT_EQ(Task_Waiting(), 1);
    Task_SetResult(gSecond, 2);
    ASSERT_LOG({1, 11, 22});
    Task_Delete(gTask);
    Task_Delete(gSecond);
}

test ManyWaitersInOrder() {
    gTask = Task_New();
    Waiter(100);
    Waiter(200);
    Waiter(300);
    ASSERT_EQ(Task_Waiting(), 3);
    Task_SetResult(gTask, 5);
    ASSERT_LOG({105, 205, 305});
    Task_Delete(gTask);
}

test AwaitInALoop() {
    for (new i; i != sizeof (gTasks); ++i) {
        gTasks[i] = Task_New();
    }

    Loop();

    for (new i; i != sizeof (gTasks); ++i) {
        Task_SetResult(gTasks[i], (i + 1) * 10);
    }

    ASSERT_LOG({10, 30, 60});

    for (new i; i != sizeof (gTasks); ++i) {
        Task_Delete(gTasks[i]);
    }
}

test DeleteDropsWaiters() {
    gTask = Task_New();
    Waiter(1);
    Waiter(2);
    ASSERT_EQ(Task_Waiting(), 2);
    ASSERT(Task_Delete(gTask));
    ASSERT_EQ(Task_Waiting(), 0);
    ASSERT_FALSE(Task_SetResult(gTask, 1));
    ASSERT_FALSE(Task_IsValid(gTask));
}

test NestedFunctionsWaitAlone() {
    gTask = Task_New();
    gSecond = Task_New();
    Outer();
    Task_SetResult(gTask, 0);
    Task_SetResult(gSecond, 9);
    ASSERT_LOG({1, 2, 3, 9});
    Task_Delete(gTask);
    Task_Delete(gSecond);
}

test ResumeInsideResume() {
    gTask = Task_New();
    gSecond = Task_New();
    Releaser();
    Released();
    Task_SetResult(gTask, 0);
    ASSERT_LOG({1, 2, 3});
    Task_Delete(gTask);
    Task_Delete(gSecond);
}

test AwaitInAHook() {
    gTask = Task_New();
    call OnAsyncProbe(40);
    Task_SetResult(gTask, 2);
    ASSERT_LOG({1, 2, 42});
    Task_Delete(gTask);
}

test AwaitInAPublic() {
    gTask = Task_New();
    CallLocalFunction("@AsyncPublic", "i", 3);
    Task_SetResult(gTask, 4);
    ASSERT_LOG({3, 7});
    Task_Delete(gTask);
}

test WaitsSomeTime() {
    Test_Async(2000);
    gSleepStart = GetTickCount();
    Sleeper();
}

test OnceTaskDeletesItself() {
    gTask = Task_New(true);
    Waiter(1);
    Task_SetResult(gTask, 1);
    ASSERT_LOG({2});
    ASSERT_FALSE(Task_IsValid(gTask));
}

test OnceTaskDoneBeforeAwait() {
    gTask = Task_New(true);
    Task_SetResult(gTask, 4);
    ASSERT(Task_IsValid(gTask));
    ASSERT_EQ(Task_Await(gTask), 4);
    ASSERT_FALSE(Task_IsValid(gTask));
}

test ServerGoesOnWhileWaiting() {
    Test_Async(3000);
    gTickTimer = SetTimer("@Tick", 10, true);
    ServerGoesOn();
}

test OldTicketsStayInvalid() {
    new const
        Task:first = Task_New()
    ;

    ASSERT(Task_IsValid(first));
    ASSERT(Task_Delete(first));
    ASSERT_FALSE(Task_IsValid(first));

    new const
        Task:second = Task_New()
    ;

    ASSERT_NE(second, first);
    ASSERT(Task_IsValid(second));
    ASSERT_FALSE(Task_IsValid(first));
    ASSERT_FALSE(Task_SetResult(first, 1));
    ASSERT_FALSE(Task_Delete(first));
    ASSERT_FALSE(Task_IsValid(Task:0));
    ASSERT_FALSE(Task_IsValid(Task:5));
    ASSERT_FALSE(Task_IsValid(INVALID_TASK));
    ASSERT(Task_Delete(second));
}

test NothingLeaks() {
    ASSERT_EQ(Task_Waiting(), 0);
    ASSERT_EQ(Task_Count(), 1);
}

main() {
}
