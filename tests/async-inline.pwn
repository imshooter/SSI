#define SSI_TESTS
#define SSI_TEST_EXIT

#include <open.mp>
#include <SSI\async>
#include <SSI\inline>
#include <SSI\test>

/**
 * await inside the body of an inline, called while the function that wrote it
 * runs and after it returned, with captured locals, numbers and a string.
 */

static
    AsyncTask:gAsyncTask = INVALID_ASYNC_TASK,
    AsyncTask:gSecond = INVALID_ASYNC_TASK,
    Inline:gClosure
;

Keep(Inline:callback<is>) {
    gClosure = callback;
}

Run(Inline:callback<is>) {
    new const
        got = Inline_CallOnce(callback, 4, "four")
    ;

    Test_Log(100 + got);
}

Later(base) {
    new const
        captured = base * 2
    ;

    new
        cells[3] = { 11, 22, 33 }
    ;

    inline OnCall(value, text[16]) {
        Test_Log(value);
        Test_Log(AsyncTask_Await(gAsyncTask) + captured + value);
        Test_Log(strlen(text));
        Test_Log(cells[2]);
        Test_Log(AsyncTask_Await(gSecond) + base);
    }

    Keep(using inline OnCall);
}

Now(base) {
    inline OnCall(value, text[16]) {
        Test_Log(value);
        Test_Log(AsyncTask_Await(gAsyncTask) + base + value);
        Test_Log(text[3]);
    }

    Run(using inline OnCall);
    Test_Log(200);
}

test InlineOutlivesItsFunction() {
    gAsyncTask = AsyncTask_New();
    gSecond = AsyncTask_New();
    Later(5);
    ASSERT_EQ(Inline_CallOnce(gClosure, 3, "sevens"), 0);
    ASSERT_LOG({3});
    ASSERT_EQ(AsyncTask_Waiting(), 1);
    AsyncTask_SetResult(gAsyncTask, 1000);
    ASSERT_LOG({1013, 6, 33});
    AsyncTask_SetResult(gSecond, 50);
    ASSERT_LOG({55});
    ASSERT_EQ(AsyncTask_Waiting(), 0);
    AsyncTask_Delete(gAsyncTask);
    AsyncTask_Delete(gSecond);
}

test InlineInsideItsFunction() {
    gAsyncTask = AsyncTask_New();
    Now(9);
    ASSERT_LOG({4, 100, 200});
    AsyncTask_SetResult(gAsyncTask, 1000);
    ASSERT_LOG({1013, 'r'});
    AsyncTask_Delete(gAsyncTask);
}

test InlineCountAfterWaits() {
    ASSERT_EQ(Inline_Count(), 0);
    ASSERT_EQ(AsyncTask_Waiting(), 0);
}

main() {
}
