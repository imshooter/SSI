#define SSI_TESTS
#define SSI_TEST_EXIT
#define MAX_ASYNC_TASKS (AsyncTaskSlot:4)
#define MAX_ASYNC_TASK_WAITS (2)

#include <open.mp>
#include <SSI\async>
#include <SSI\test>

/**
 * The limits of SSI\async with small pools: a fifth async task is refused,
 * slots come back after a delete and a resume, and tickets of reused slots
 * differ.
 */

static
    AsyncTask:gAsyncTask = INVALID_ASYNC_TASK
;

Waits() {
    Test_Log(AsyncTask_Await(gAsyncTask));
}

test FifthTaskIsRefused() {
    new
        AsyncTask:asyncTasks[4]
    ;

    for (new i; i != 4; ++i) {
        asyncTasks[i] = AsyncTask_New();
        ASSERT_NE(asyncTasks[i], INVALID_ASYNC_TASK);
    }

    ASSERT_EQ(AsyncTask_New(), INVALID_ASYNC_TASK);
    ASSERT_EQ(AsyncTask_Count(), 4);
    ASSERT(AsyncTask_Delete(asyncTasks[2]));

    new const
        AsyncTask:again = AsyncTask_New()
    ;

    ASSERT_NE(again, INVALID_ASYNC_TASK);
    ASSERT_NE(again, asyncTasks[2]);
    ASSERT_FALSE(AsyncTask_IsValid(asyncTasks[2]));

    for (new i; i != 4; ++i) {
        AsyncTask_Delete(asyncTasks[i]);
    }

    AsyncTask_Delete(again);
    ASSERT_EQ(AsyncTask_Count(), 0);
}

test WaitSlotsComeBack() {
    gAsyncTask = AsyncTask_New();

    for (new round; round != 3; ++round) {
        Waits();
        Waits();
        ASSERT_EQ(AsyncTask_Waiting(), 2);
        AsyncTask_SetResult(gAsyncTask, round);
        ASSERT_EQ(AsyncTask_Waiting(), 0);
        AsyncTask_Delete(gAsyncTask);
        gAsyncTask = AsyncTask_New();
    }

    ASSERT_LOG({0, 0, 1, 1, 2, 2});
    AsyncTask_Delete(gAsyncTask);
    ASSERT_EQ(AsyncTask_Count(), 0);
}

main() {
}
