#define SSI_TESTS
#define SSI_TEST_EXIT
#define MAX_PROMISES (PromiseSlot:4)
#define MAX_PROMISE_WAITS (2)

#include <open.mp>
#include <SSI\async>
#include <SSI\test>

/**
 * The limits of SSI\async with small pools: a fifth promise is refused, slots
 * come back after a delete and a resume, and tickets of reused slots differ.
 */

static
    Promise:gPromise = INVALID_PROMISE
;

Waits() {
    Test_Log(Promise_Await(gPromise));
}

test FifthPromiseIsRefused() {
    new
        Promise:promises[4]
    ;

    for (new i; i != 4; ++i) {
        promises[i] = Promise_New();
        ASSERT_NE(promises[i], INVALID_PROMISE);
    }

    ASSERT_EQ(Promise_New(), INVALID_PROMISE);
    ASSERT_EQ(Promise_Count(), 4);
    ASSERT(Promise_Delete(promises[2]));

    new const
        Promise:again = Promise_New()
    ;

    ASSERT_NE(again, INVALID_PROMISE);
    ASSERT_NE(again, promises[2]);
    ASSERT_FALSE(Promise_IsValid(promises[2]));

    for (new i; i != 4; ++i) {
        Promise_Delete(promises[i]);
    }

    Promise_Delete(again);
    ASSERT_EQ(Promise_Count(), 0);
}

test WaitSlotsComeBack() {
    gPromise = Promise_New();

    for (new round; round != 3; ++round) {
        Waits();
        Waits();
        ASSERT_EQ(Promise_Waiting(), 2);
        Promise_SetResult(gPromise, round);
        ASSERT_EQ(Promise_Waiting(), 0);
        Promise_Delete(gPromise);
        gPromise = Promise_New();
    }

    ASSERT_LOG({0, 0, 1, 1, 2, 2});
    Promise_Delete(gPromise);
    ASSERT_EQ(Promise_Count(), 0);
}

main() {
}
