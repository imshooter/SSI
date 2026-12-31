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
    Promise:gPromise = INVALID_PROMISE,
    Promise:gSecond = INVALID_PROMISE,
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
        Test_Log(Promise_Await(gPromise) + captured + value);
        Test_Log(strlen(text));
        Test_Log(cells[2]);
        Test_Log(Promise_Await(gSecond) + base);
    }

    Keep(using inline OnCall);
}

Now(base) {
    inline OnCall(value, text[16]) {
        Test_Log(value);
        Test_Log(Promise_Await(gPromise) + base + value);
        Test_Log(text[3]);
    }

    Run(using inline OnCall);
    Test_Log(200);
}

test InlineAwaitsAfterItsFunction() {
    gPromise = Promise_New();
    gSecond = Promise_New();
    Later(5);
    ASSERT_EQ(Inline_CallOnce(gClosure, 3, "sevens"), 0);
    ASSERT_LOG({3});
    ASSERT_EQ(Promise_Waiting(), 1);
    Promise_SetResult(gPromise, 1000);
    ASSERT_LOG({1013, 6, 33});
    Promise_SetResult(gSecond, 50);
    ASSERT_LOG({55});
    ASSERT_EQ(Promise_Waiting(), 0);
    Promise_Delete(gPromise);
    Promise_Delete(gSecond);
}

test InlineAwaitsInsideItsFunction() {
    gPromise = Promise_New();
    Now(9);
    ASSERT_LOG({4, 100, 200});
    Promise_SetResult(gPromise, 1000);
    ASSERT_LOG({1013, 'r'});
    Promise_Delete(gPromise);
}

test InlineCountAfterWaits() {
    ASSERT_EQ(Inline_Count(), 0);
    ASSERT_EQ(Promise_Waiting(), 0);
}

main() {
}
