#define SSI_TESTS
#define SSI_TEST_EXIT
#define SSI_ASYNC_LINKS (4)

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

/**
 * AsyncTask_All and AsyncTask_Any: every async task, the first one, results
 * read after the await, async tasks done already, none given, deleted async
 * tasks, the same async task twice, joins of joins, owners, async functions
 * running together, a timeout, and links freed for reuse.
 */

WaitsForAll(AsyncTask:a, AsyncTask:b, AsyncTask:c) {
    Test_Log(await AsyncTask_All(a, b, c));
    Test_Log(AsyncTask_Result(a) + AsyncTask_Result(b) + AsyncTask_Result(c));
}

WaitsForPair(AsyncTask:a, AsyncTask:b) {
    Test_Log(await AsyncTask_All(a, b));
}

WaitsForAny(AsyncTask:a, AsyncTask:b) {
    Test_Log(await AsyncTask_Any(a, b));
}

WaitsOwned(AsyncTask:a, AsyncTask:b) {
    Test_Log(await<Vehicle:3> AsyncTask_All(a, b));
}

async AsyncTask:Delay(interval, value) {
    await After(interval);

    return async value;
}

test AllWaitsForEvery() {
    new const
        AsyncTask:a = AsyncTask_New(),
        AsyncTask:b = AsyncTask_New(),
        AsyncTask:c = AsyncTask_New()
    ;

    WaitsForAll(a, b, c);
    ASSERT_EQ(AsyncTask_Waiting(), 1);
    AsyncTask_SetResult(a, 1);
    AsyncTask_SetResult(b, 2);
    Test_Log(99);
    ASSERT_LOG({99});
    AsyncTask_SetResult(c, 3);
    ASSERT_LOG({0, 6});
    ASSERT_EQ(AsyncTask_Waiting(), 0);
    ASSERT_EQ(AsyncTask_Count(), 3);
    AsyncTask_Delete(a);
    AsyncTask_Delete(b);
    AsyncTask_Delete(c);
}

test AnyGivesThePlace() {
    new const
        AsyncTask:a = AsyncTask_New(),
        AsyncTask:b = AsyncTask_New()
    ;

    WaitsForAny(a, b);
    AsyncTask_SetResult(b, 5);
    ASSERT_LOG({1});
    AsyncTask_SetResult(a, 5);
    Test_Log(99);
    ASSERT_LOG({99});
    ASSERT_EQ(AsyncTask_Waiting(), 0);
    AsyncTask_Delete(a);
    AsyncTask_Delete(b);
    ASSERT_EQ(AsyncTask_Count(), 0);
}

test DoneAlready() {
    new const
        AsyncTask:a = AsyncTask_New(),
        AsyncTask:b = AsyncTask_New()
    ;

    AsyncTask_SetResult(b, 1);

    new const
        any = await AsyncTask_Any(a, b)
    ;

    ASSERT_EQ(any, 1);
    AsyncTask_SetResult(a, 1);

    new const
        all = await AsyncTask_All(a, b)
    ;

    ASSERT_EQ(all, 0);
    AsyncTask_Delete(a);
    AsyncTask_Delete(b);
    ASSERT_EQ(AsyncTask_Count(), 0);
}

test NoneGiven() {
    new const
        all = await AsyncTask_All(),
        any = await AsyncTask_Any()
    ;

    ASSERT_EQ(all, 0);
    ASSERT_EQ(any, -1);
    ASSERT_EQ(AsyncTask_Count(), 0);
}

test DeletedTaskDeletesAll() {
    new const
        AsyncTask:a = AsyncTask_New(),
        AsyncTask:b = AsyncTask_New()
    ;

    WaitsForPair(a, b);
    AsyncTask_Delete(a);
    ASSERT_EQ(AsyncTask_Waiting(), 0);
    ASSERT_EQ(AsyncTask_Count(), 1);
    AsyncTask_SetResult(b, 1);
    Test_Log(99);
    ASSERT_LOG({99});
    AsyncTask_Delete(b);
}

test AnyGoesOnWhileOneIsLeft() {
    new
        AsyncTask:a = AsyncTask_New(),
        AsyncTask:b = AsyncTask_New()
    ;

    WaitsForAny(a, b);
    AsyncTask_Delete(a);
    ASSERT_EQ(AsyncTask_Waiting(), 1);
    AsyncTask_SetResult(b, 1);
    ASSERT_LOG({1});
    AsyncTask_Delete(b);

    a = AsyncTask_New();
    b = AsyncTask_New();
    WaitsForAny(a, b);
    AsyncTask_Delete(b);
    AsyncTask_Delete(a);
    ASSERT_EQ(AsyncTask_Waiting(), 0);
    ASSERT_EQ(AsyncTask_Count(), 0);
}

test SameTaskTwice() {
    new const
        AsyncTask:a = AsyncTask_New()
    ;

    WaitsForPair(a, a);
    AsyncTask_SetResult(a, 1);
    ASSERT_LOG({0});
    WaitsForAny(a, a);
    ASSERT_LOG({0});
    AsyncTask_Delete(a);
    ASSERT_EQ(AsyncTask_Count(), 0);
}

test JoinsOfJoins() {
    new const
        AsyncTask:a = AsyncTask_New(),
        AsyncTask:b = AsyncTask_New(),
        AsyncTask:c = AsyncTask_New()
    ;

    new const
        AsyncTask:any = AsyncTask_Any(a, b)
    ;

    WaitsForPair(any, c);
    AsyncTask_SetResult(c, 1);
    AsyncTask_SetResult(b, 1);
    ASSERT_LOG({0});
    ASSERT_EQ(AsyncTask_Result(any), 1);
    AsyncTask_Delete(any);
    AsyncTask_Delete(a);
    AsyncTask_Delete(b);
    AsyncTask_Delete(c);
    ASSERT_EQ(AsyncTask_Count(), 0);
}

WaitsForOne(AsyncTask:a) {
    Test_Log(AsyncTask_Await(a) + 10);
}

test LetGoInsideItsOwnResult() {
    Test_Async(1000);

    new const
        AsyncTask:a = AsyncTask_New(true),
        AsyncTask:inner = AsyncTask_All(a)
    ;

    WaitsForPair(a, inner);
    WaitsForOne(a);
    AsyncTask_SetResult(a, 5);
    ASSERT_LOG({0, 15});
    ASSERT(AsyncTask_IsValid(a));
    ASSERT_EQ(AsyncTask_Waiting(), 0);

    new const
        AsyncTask:b = AsyncTask_New(true),
        AsyncTask:c = AsyncTask_New()
    ;

    WaitsForAll(b, b, c);
    AsyncTask_SetResult(b, 2);
    AsyncTask_SetResult(c, 1);
    ASSERT_LOG({0, 5});
    AsyncTask_Delete(c);
    ASSERT_EQ(AsyncTask_Count(), 3);
    SetTimer("@SweptCheck", 20, false);
}

forward @SweptCheck();
public @SweptCheck() {
    ASSERT_EQ(AsyncTask_Count(), 0);
    Test_Done();
}

test OwnerFreesAll() {
    new const
        AsyncTask:a = AsyncTask_New(),
        AsyncTask:b = AsyncTask_New()
    ;

    WaitsOwned(a, b);
    ASSERT_EQ(AsyncTask_FreeOwned(Vehicle:3), 1);
    ASSERT_EQ(AsyncTask_Waiting(), 0);
    AsyncTask_SetResult(a, 1);
    AsyncTask_SetResult(b, 1);
    Test_Log(99);
    ASSERT_LOG({99});
    AsyncTask_Delete(a);
    AsyncTask_Delete(b);
    ASSERT_EQ(AsyncTask_Count(), 0);
}

test RunTogether() {
    Test_Async(2000);
    WaitsTogether();
}

WaitsTogether() {
    new const
        start = GetTickCount(),
        AsyncTask:a = Delay(200, 4),
        AsyncTask:b = Delay(250, 5)
    ;

    await AsyncTask_All(a, b);

    new const
        elapsed = GetTickCount() - start
    ;

    ASSERT_GE(elapsed, 240);
    ASSERT_LT(elapsed, 400);
    ASSERT_EQ(AsyncTask_Result(a) + AsyncTask_Result(b), 9);

    switch (await AsyncTask_Any(Delay(300, 1), After(100))) {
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
    ASSERT_EQ(AsyncTask_Count(), 0);

    for (new round; round != 3; ++round) {
        new const
            AsyncTask:a = AsyncTask_New(),
            AsyncTask:b = AsyncTask_New(),
            AsyncTask:c = AsyncTask_New(),
            AsyncTask:d = AsyncTask_New()
        ;

        new const
            AsyncTask:all = AsyncTask_All(a, b, c, d)
        ;

        ASSERT(AsyncTask_IsValid(all));
        AsyncTask_SetResult(a, 1);
        AsyncTask_SetResult(b, 1);
        AsyncTask_SetResult(c, 1);
        AsyncTask_SetResult(d, 1);
        ASSERT(AsyncTask_IsDone(all));
        AsyncTask_Delete(all);
        AsyncTask_Delete(a);
        AsyncTask_Delete(b);
        AsyncTask_Delete(c);
        AsyncTask_Delete(d);
    }

    ASSERT_EQ(AsyncTask_Count(), 0);
    Test_Done();
}

static
    AsyncTask:gKept = INVALID_ASYNC_TASK
;

async AsyncTask:Now(value) {
    return async value;
}

test HoldsWhatIsDoneAlready() {
    Test_Async(2000);
    WaitsWithOneDone();
}

WaitsWithOneDone() {
    new const
        AsyncTask:a = Now(3),
        AsyncTask:b = Delay(100, 4)
    ;

    await AsyncTask_All(a, b);
    ASSERT_EQ(AsyncTask_Result(a) + AsyncTask_Result(b), 7);
    ASSERT_EQ(AsyncTask_Await(a), 3);
    SetTimer("@HoldsCheck", 50, false);
}

forward @HoldsCheck();
public @HoldsCheck() {
    ASSERT_EQ(AsyncTask_Count(), 0);

    new const
        AsyncTask:a = AsyncTask_New(true),
        AsyncTask:b = AsyncTask_New(true),
        AsyncTask:all = AsyncTask_All(a, b)
    ;

    AsyncTask_SetResult(a, 1);
    AsyncTask_Keep(a);
    AsyncTask_SetResult(b, 1);
    ASSERT(AsyncTask_IsDone(all));
    gKept = a;
    SetTimer("@KeepCheck", 50, false);
}

forward @KeepCheck();
public @KeepCheck() {
    ASSERT(AsyncTask_IsValid(gKept));
    ASSERT_EQ(AsyncTask_Count(), 1);
    AsyncTask_Delete(gKept);
    ASSERT_EQ(AsyncTask_Count(), 0);
    Test_Done();
}

test NothingLeaks() {
    ASSERT_EQ(AsyncTask_Waiting(), 0);
    ASSERT_EQ(AsyncTask_Count(), 0);
}

main() {
}
