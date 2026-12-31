#define SSI_TESTS
#define SSI_TEST_EXIT
#define MAX_TASKS (TaskRecord:4)
#define MAX_TASK_WAITS (2)

#include <open.mp>
#include <SSI\async>
#include <SSI\test>

/**
 * The limits of SSI\async with small pools: a fifth task is refused, slots
 * come back after a delete and a resume, and tickets of reused slots differ.
 */

static
    Task:gTask = INVALID_TASK
;

Waits() {
    Test_Log(Task_Await(gTask));
}

test FifthTaskIsRefused() {
    new
        Task:tasks[4]
    ;

    for (new i; i != 4; ++i) {
        tasks[i] = Task_New();
        ASSERT_NE(tasks[i], INVALID_TASK);
    }

    ASSERT_EQ(Task_New(), INVALID_TASK);
    ASSERT_EQ(Task_Count(), 4);
    ASSERT(Task_Delete(tasks[2]));

    new const
        Task:again = Task_New()
    ;

    ASSERT_NE(again, INVALID_TASK);
    ASSERT_NE(again, tasks[2]);
    ASSERT_FALSE(Task_IsValid(tasks[2]));

    for (new i; i != 4; ++i) {
        Task_Delete(tasks[i]);
    }

    Task_Delete(again);
    ASSERT_EQ(Task_Count(), 0);
}

test WaitSlotsComeBack() {
    gTask = Task_New();

    for (new round; round != 3; ++round) {
        Waits();
        Waits();
        ASSERT_EQ(Task_Waiting(), 2);
        Task_SetResult(gTask, round);
        ASSERT_EQ(Task_Waiting(), 0);
        Task_Delete(gTask);
        gTask = Task_New();
    }

    ASSERT_LOG({0, 0, 1, 1, 2, 2});
    Task_Delete(gTask);
    ASSERT_EQ(Task_Count(), 0);
}

main() {
}
