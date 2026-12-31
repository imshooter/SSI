#define SSI_TESTS
#define SSI_TEST_EXIT
#define SSI_ASYNC_LINKS (4)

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

/**
 * Promise_All and Promise_Any: every promise, the first one, results read after
 * the await, promises done already, none given, deleted promises, the same
 * promise twice, joins of joins, owners, async functions running together, a
 * timeout, and links freed for reuse.
 */

WaitsForAll(Promise:a, Promise:b, Promise:c) {
    Test_Log(await Promise_All(a, b, c));
    Test_Log(Promise_Result(a) + Promise_Result(b) + Promise_Result(c));
}

WaitsForPair(Promise:a, Promise:b) {
    Test_Log(await Promise_All(a, b));
}

WaitsForAny(Promise:a, Promise:b) {
    Test_Log(await Promise_Any(a, b));
}

WaitsOwned(Promise:a, Promise:b) {
    Test_Log(await<Vehicle:3> Promise_All(a, b));
}

async Promise:Delay(interval, value) {
    await After(interval);

    return async value;
}

test AllWaitsForEvery() {
    new const
        Promise:a = Promise_New(),
        Promise:b = Promise_New(),
        Promise:c = Promise_New()
    ;

    WaitsForAll(a, b, c);
    ASSERT_EQ(Promise_Waiting(), 1);
    Promise_SetResult(a, 1);
    Promise_SetResult(b, 2);
    Test_Log(99);
    ASSERT_LOG({99});
    Promise_SetResult(c, 3);
    ASSERT_LOG({0, 6});
    ASSERT_EQ(Promise_Waiting(), 0);
    ASSERT_EQ(Promise_Count(), 3);
    Promise_Delete(a);
    Promise_Delete(b);
    Promise_Delete(c);
}

test AnyGivesThePlace() {
    new const
        Promise:a = Promise_New(),
        Promise:b = Promise_New()
    ;

    WaitsForAny(a, b);
    Promise_SetResult(b, 5);
    ASSERT_LOG({1});
    Promise_SetResult(a, 5);
    Test_Log(99);
    ASSERT_LOG({99});
    ASSERT_EQ(Promise_Waiting(), 0);
    Promise_Delete(a);
    Promise_Delete(b);
    ASSERT_EQ(Promise_Count(), 0);
}

test DoneAlready() {
    new const
        Promise:a = Promise_New(),
        Promise:b = Promise_New()
    ;

    Promise_SetResult(b, 1);

    new const
        any = await Promise_Any(a, b)
    ;

    ASSERT_EQ(any, 1);
    Promise_SetResult(a, 1);

    new const
        all = await Promise_All(a, b)
    ;

    ASSERT_EQ(all, 0);
    Promise_Delete(a);
    Promise_Delete(b);
    ASSERT_EQ(Promise_Count(), 0);
}

test NoneGiven() {
    new const
        all = await Promise_All(),
        any = await Promise_Any()
    ;

    ASSERT_EQ(all, 0);
    ASSERT_EQ(any, -1);
    ASSERT_EQ(Promise_Count(), 0);
}

test DeletedPromiseDeletesAll() {
    new const
        Promise:a = Promise_New(),
        Promise:b = Promise_New()
    ;

    WaitsForPair(a, b);
    Promise_Delete(a);
    ASSERT_EQ(Promise_Waiting(), 0);
    ASSERT_EQ(Promise_Count(), 1);
    Promise_SetResult(b, 1);
    Test_Log(99);
    ASSERT_LOG({99});
    Promise_Delete(b);
}

test AnyGoesOnWhileOneIsLeft() {
    new
        Promise:a = Promise_New(),
        Promise:b = Promise_New()
    ;

    WaitsForAny(a, b);
    Promise_Delete(a);
    ASSERT_EQ(Promise_Waiting(), 1);
    Promise_SetResult(b, 1);
    ASSERT_LOG({1});
    Promise_Delete(b);

    a = Promise_New();
    b = Promise_New();
    WaitsForAny(a, b);
    Promise_Delete(b);
    Promise_Delete(a);
    ASSERT_EQ(Promise_Waiting(), 0);
    ASSERT_EQ(Promise_Count(), 0);
}

test SamePromiseTwice() {
    new const
        Promise:a = Promise_New()
    ;

    WaitsForPair(a, a);
    Promise_SetResult(a, 1);
    ASSERT_LOG({0});
    WaitsForAny(a, a);
    ASSERT_LOG({0});
    Promise_Delete(a);
    ASSERT_EQ(Promise_Count(), 0);
}

test JoinsOfJoins() {
    new const
        Promise:a = Promise_New(),
        Promise:b = Promise_New(),
        Promise:c = Promise_New()
    ;

    new const
        Promise:any = Promise_Any(a, b)
    ;

    WaitsForPair(any, c);
    Promise_SetResult(c, 1);
    Promise_SetResult(b, 1);
    ASSERT_LOG({0});
    ASSERT_EQ(Promise_Result(any), 1);
    Promise_Delete(any);
    Promise_Delete(a);
    Promise_Delete(b);
    Promise_Delete(c);
    ASSERT_EQ(Promise_Count(), 0);
}

WaitsForOne(Promise:a) {
    Test_Log(Promise_Await(a) + 10);
}

test LetGoInsideItsOwnResult() {
    Test_Async(1000);

    new const
        Promise:a = Promise_New(true),
        Promise:inner = Promise_All(a)
    ;

    WaitsForPair(a, inner);
    WaitsForOne(a);
    Promise_SetResult(a, 5);
    ASSERT_LOG({0, 15});
    ASSERT(Promise_IsValid(a));
    ASSERT_EQ(Promise_Waiting(), 0);

    new const
        Promise:b = Promise_New(true),
        Promise:c = Promise_New()
    ;

    WaitsForAll(b, b, c);
    Promise_SetResult(b, 2);
    Promise_SetResult(c, 1);
    ASSERT_LOG({0, 5});
    Promise_Delete(c);
    ASSERT_EQ(Promise_Count(), 3);
    SetTimer("@SweptCheck", 20, false);
}

forward @SweptCheck();
public @SweptCheck() {
    ASSERT_EQ(Promise_Count(), 0);
    Test_Done();
}

test OwnerFreesAll() {
    new const
        Promise:a = Promise_New(),
        Promise:b = Promise_New()
    ;

    WaitsOwned(a, b);
    ASSERT_EQ(Promise_FreeOwned(Vehicle:3), 1);
    ASSERT_EQ(Promise_Waiting(), 0);
    Promise_SetResult(a, 1);
    Promise_SetResult(b, 1);
    Test_Log(99);
    ASSERT_LOG({99});
    Promise_Delete(a);
    Promise_Delete(b);
    ASSERT_EQ(Promise_Count(), 0);
}

test RunTogether() {
    Test_Async(2000);
    WaitsTogether();
}

WaitsTogether() {
    new const
        start = GetTickCount(),
        Promise:a = Delay(200, 4),
        Promise:b = Delay(250, 5)
    ;

    await Promise_All(a, b);

    new const
        elapsed = GetTickCount() - start
    ;

    ASSERT_GE(elapsed, 240);
    ASSERT_LT(elapsed, 400);
    ASSERT_EQ(Promise_Result(a) + Promise_Result(b), 9);

    switch (await Promise_Any(Delay(300, 1), After(100))) {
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
    ASSERT_EQ(Promise_Count(), 0);

    for (new round; round != 3; ++round) {
        new const
            Promise:a = Promise_New(),
            Promise:b = Promise_New(),
            Promise:c = Promise_New(),
            Promise:d = Promise_New()
        ;

        new const
            Promise:all = Promise_All(a, b, c, d)
        ;

        ASSERT(Promise_IsValid(all));
        Promise_SetResult(a, 1);
        Promise_SetResult(b, 1);
        Promise_SetResult(c, 1);
        Promise_SetResult(d, 1);
        ASSERT(Promise_IsDone(all));
        Promise_Delete(all);
        Promise_Delete(a);
        Promise_Delete(b);
        Promise_Delete(c);
        Promise_Delete(d);
    }

    ASSERT_EQ(Promise_Count(), 0);
    Test_Done();
}

static
    Promise:gKept = INVALID_PROMISE
;

async Promise:Now(value) {
    return async value;
}

test HoldsWhatIsDoneAlready() {
    Test_Async(2000);
    WaitsWithOneDone();
}

WaitsWithOneDone() {
    new const
        Promise:a = Now(3),
        Promise:b = Delay(100, 4)
    ;

    await Promise_All(a, b);
    ASSERT_EQ(Promise_Result(a) + Promise_Result(b), 7);
    ASSERT_EQ(Promise_Await(a), 3);
    SetTimer("@HoldsCheck", 50, false);
}

forward @HoldsCheck();
public @HoldsCheck() {
    ASSERT_EQ(Promise_Count(), 0);

    new const
        Promise:a = Promise_New(true),
        Promise:b = Promise_New(true),
        Promise:all = Promise_All(a, b)
    ;

    Promise_SetResult(a, 1);
    Promise_Keep(a);
    Promise_SetResult(b, 1);
    ASSERT(Promise_IsDone(all));
    gKept = a;
    SetTimer("@KeepCheck", 50, false);
}

forward @KeepCheck();
public @KeepCheck() {
    ASSERT(Promise_IsValid(gKept));
    ASSERT_EQ(Promise_Count(), 1);
    Promise_Delete(gKept);
    ASSERT_EQ(Promise_Count(), 0);
    Test_Done();
}

test NothingLeaks() {
    ASSERT_EQ(Promise_Waiting(), 0);
    ASSERT_EQ(Promise_Count(), 0);
}

main() {
}
