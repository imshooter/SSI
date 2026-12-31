#define SSI_TESTS
#define SSI_TEST_EXIT
#define SSI_ASYNC_LINKS (4)

#include <open.mp>
#include <SSI\async>
#include <SSI\test>

/**
 * Task_All and Task_Any: every task, the first one, results read after the
 * await, tasks done already, none given, deleted tasks, the same task twice,
 * joins of joins, owners, async functions running together, a timeout, and
 * links freed for reuse.
 */

WaitsForAll(Task:a, Task:b, Task:c) {
    Test_Log(await Task_All(a, b, c));
    Test_Log(Task_Result(a) + Task_Result(b) + Task_Result(c));
}

WaitsForPair(Task:a, Task:b) {
    Test_Log(await Task_All(a, b));
}

WaitsForAny(Task:a, Task:b) {
    Test_Log(await Task_Any(a, b));
}

WaitsOwned(Task:a, Task:b) {
    Test_Log(await<Vehicle:3> Task_All(a, b));
}

async Task:Delay(interval, value) {
    await Task_Ms(interval);

    return async value;
}

test AllWaitsForEvery() {
    new const
        Task:a = Task_New(),
        Task:b = Task_New(),
        Task:c = Task_New()
    ;

    WaitsForAll(a, b, c);
    ASSERT_EQ(Task_Waiting(), 1);
    Task_SetResult(a, 1);
    Task_SetResult(b, 2);
    Test_Log(99);
    ASSERT_LOG({99});
    Task_SetResult(c, 3);
    ASSERT_LOG({0, 6});
    ASSERT_EQ(Task_Waiting(), 0);
    ASSERT_EQ(Task_Count(), 3);
    Task_Delete(a);
    Task_Delete(b);
    Task_Delete(c);
}

test AnyGivesThePlace() {
    new const
        Task:a = Task_New(),
        Task:b = Task_New()
    ;

    WaitsForAny(a, b);
    Task_SetResult(b, 5);
    ASSERT_LOG({1});
    Task_SetResult(a, 5);
    Test_Log(99);
    ASSERT_LOG({99});
    ASSERT_EQ(Task_Waiting(), 0);
    Task_Delete(a);
    Task_Delete(b);
    ASSERT_EQ(Task_Count(), 0);
}

test DoneAlready() {
    new const
        Task:a = Task_New(),
        Task:b = Task_New()
    ;

    Task_SetResult(b, 1);

    new const
        any = await Task_Any(a, b)
    ;

    ASSERT_EQ(any, 1);
    Task_SetResult(a, 1);

    new const
        all = await Task_All(a, b)
    ;

    ASSERT_EQ(all, 0);
    Task_Delete(a);
    Task_Delete(b);
    ASSERT_EQ(Task_Count(), 0);
}

test NoneGiven() {
    new const
        all = await Task_All(),
        any = await Task_Any()
    ;

    ASSERT_EQ(all, 0);
    ASSERT_EQ(any, -1);
    ASSERT_EQ(Task_Count(), 0);
}

test DeletedTaskDeletesAll() {
    new const
        Task:a = Task_New(),
        Task:b = Task_New()
    ;

    WaitsForPair(a, b);
    Task_Delete(a);
    ASSERT_EQ(Task_Waiting(), 0);
    ASSERT_EQ(Task_Count(), 1);
    Task_SetResult(b, 1);
    Test_Log(99);
    ASSERT_LOG({99});
    Task_Delete(b);
}

test AnyGoesOnWhileOneIsLeft() {
    new
        Task:a = Task_New(),
        Task:b = Task_New()
    ;

    WaitsForAny(a, b);
    Task_Delete(a);
    ASSERT_EQ(Task_Waiting(), 1);
    Task_SetResult(b, 1);
    ASSERT_LOG({1});
    Task_Delete(b);

    a = Task_New();
    b = Task_New();
    WaitsForAny(a, b);
    Task_Delete(b);
    Task_Delete(a);
    ASSERT_EQ(Task_Waiting(), 0);
    ASSERT_EQ(Task_Count(), 0);
}

test SameTaskTwice() {
    new const
        Task:a = Task_New()
    ;

    WaitsForPair(a, a);
    Task_SetResult(a, 1);
    ASSERT_LOG({0});
    WaitsForAny(a, a);
    ASSERT_LOG({0});
    Task_Delete(a);
    ASSERT_EQ(Task_Count(), 0);
}

test JoinsOfJoins() {
    new const
        Task:a = Task_New(),
        Task:b = Task_New(),
        Task:c = Task_New()
    ;

    new const
        Task:any = Task_Any(a, b)
    ;

    WaitsForPair(any, c);
    Task_SetResult(c, 1);
    Task_SetResult(b, 1);
    ASSERT_LOG({0});
    ASSERT_EQ(Task_Result(any), 1);
    Task_Delete(any);
    Task_Delete(a);
    Task_Delete(b);
    Task_Delete(c);
    ASSERT_EQ(Task_Count(), 0);
}

WaitsForOne(Task:a) {
    Test_Log(Task_Await(a) + 10);
}

test LetGoInsideItsOwnResult() {
    Test_Async(1000);

    new const
        Task:a = Task_New(true),
        Task:inner = Task_All(a)
    ;

    WaitsForPair(a, inner);
    WaitsForOne(a);
    Task_SetResult(a, 5);
    ASSERT_LOG({0, 15});
    ASSERT(Task_IsValid(a));
    ASSERT_EQ(Task_Waiting(), 0);

    new const
        Task:b = Task_New(true),
        Task:c = Task_New()
    ;

    WaitsForAll(b, b, c);
    Task_SetResult(b, 2);
    Task_SetResult(c, 1);
    ASSERT_LOG({0, 5});
    Task_Delete(c);
    ASSERT_EQ(Task_Count(), 3);
    SetTimer("@SweptCheck", 20, false);
}

forward @SweptCheck();
public @SweptCheck() {
    ASSERT_EQ(Task_Count(), 0);
    Test_Done();
}

test OwnerFreesAll() {
    new const
        Task:a = Task_New(),
        Task:b = Task_New()
    ;

    WaitsOwned(a, b);
    ASSERT_EQ(Task_FreeOwned(Vehicle:3), 1);
    ASSERT_EQ(Task_Waiting(), 0);
    Task_SetResult(a, 1);
    Task_SetResult(b, 1);
    Test_Log(99);
    ASSERT_LOG({99});
    Task_Delete(a);
    Task_Delete(b);
    ASSERT_EQ(Task_Count(), 0);
}

test RunTogether() {
    Test_Async(2000);
    WaitsTogether();
}

WaitsTogether() {
    new const
        start = GetTickCount(),
        Task:a = Delay(200, 4),
        Task:b = Delay(250, 5)
    ;

    await Task_All(a, b);

    new const
        elapsed = GetTickCount() - start
    ;

    ASSERT_GE(elapsed, 240);
    ASSERT_LT(elapsed, 400);
    ASSERT_EQ(Task_Result(a) + Task_Result(b), 9);

    switch (await Task_Any(Delay(300, 1), Task_Ms(100))) {
        case 0: {
            ASSERT(false);
        }
        case 1: {
            Test_Log(1);
        }
    }

    ASSERT_LOG({1});
    ASSERT_LT(GetTickCount() - start, 500);
    SetTimer("@LinksCheck", 400, false);
}

forward @LinksCheck();
public @LinksCheck() {
    ASSERT_EQ(Task_Count(), 0);

    for (new round; round != 3; ++round) {
        new const
            Task:a = Task_New(),
            Task:b = Task_New(),
            Task:c = Task_New(),
            Task:d = Task_New()
        ;

        new const
            Task:all = Task_All(a, b, c, d)
        ;

        ASSERT(Task_IsValid(all));
        Task_SetResult(a, 1);
        Task_SetResult(b, 1);
        Task_SetResult(c, 1);
        Task_SetResult(d, 1);
        ASSERT(Task_IsDone(all));
        Task_Delete(all);
        Task_Delete(a);
        Task_Delete(b);
        Task_Delete(c);
        Task_Delete(d);
    }

    ASSERT_EQ(Task_Count(), 0);
    Test_Done();
}

static
    Task:gKept = INVALID_TASK
;

async Task:Now(value) {
    return async value;
}

test HoldsWhatIsDoneAlready() {
    Test_Async(2000);
    WaitsWithOneDone();
}

WaitsWithOneDone() {
    new const
        Task:a = Now(3),
        Task:b = Delay(100, 4)
    ;

    await Task_All(a, b);
    ASSERT_EQ(Task_Result(a) + Task_Result(b), 7);
    ASSERT_EQ(Task_Await(a), 3);
    SetTimer("@HoldsCheck", 50, false);
}

forward @HoldsCheck();
public @HoldsCheck() {
    ASSERT_EQ(Task_Count(), 0);

    new const
        Task:a = Task_New(true),
        Task:b = Task_New(true),
        Task:all = Task_All(a, b)
    ;

    Task_SetResult(a, 1);
    Task_Keep(a);
    Task_SetResult(b, 1);
    ASSERT(Task_IsDone(all));
    gKept = a;
    SetTimer("@KeepCheck", 50, false);
}

forward @KeepCheck();
public @KeepCheck() {
    ASSERT(Task_IsValid(gKept));
    ASSERT_EQ(Task_Count(), 1);
    Task_Delete(gKept);
    ASSERT_EQ(Task_Count(), 0);
    Test_Done();
}

test NothingLeaks() {
    ASSERT_EQ(Task_Waiting(), 0);
    ASSERT_EQ(Task_Count(), 0);
}

main() {
}
