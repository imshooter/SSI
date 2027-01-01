#define SSI_TESTS
#define SSI_TEST_EXIT

#include <open.mp>
#include <SSI\test>
#include <SSI\hooks>

forward OnTiers(a);
public OnTiers(a) {
    Test_Log(20);

    return 0;
}

hook late OnTiers(a) {
    Test_Log(30);

    return 0;
}

hook OnTiers(a) {
    Test_Log(10);

    return a == 1 ? ~1 : 0;
}

hook late OnLateOnly(a) {
    Test_Log(2);

    return 0;
}

forward OnLibrary(a);
forward Lib_OnLibrary(a);

public OnLibrary(a) {
    Test_Log(50);

    return Lib_OnLibrary(a);
}

#define _ALS_OnLibrary
#define OnLibrary Lib_OnLibrary

forward OnMarkE(a);
public OnMarkE(a) {
    return 0;
}

forward OnMarkL(a);
public OnMarkL(a) {
    return 0;
}

hook late OnMarkL(a) {
    Test_Log(3);

    return 0;
}

hook OnBetween(a) {
    Test_Log(1);

    return 0;
}

#include <SSI\hooks>

hook early OnTiers(a) {
    Test_Log(1);

    return 0;
}

hook OnTiers(a) {
    Test_Log(11);

    return 0;
}

hook late OnTiers(a) {
    Test_Log(31);

    return a == 2 ? 1 : 0;
}

hook early OnTiers@1(a) {
    Test_Log(2);

    return a == 3 ? ~0 : 0;
}

hook OnLateOnly(a) {
    Test_Log(1);

    return 0;
}

public OnLibrary(a) {
    Test_Log(60);

    return 0;
}

hook late OnLibrary(a) {
    Test_Log(70);

    return 0;
}

hook OnLibrary(a) {
    Test_Log(40);

    return 0;
}

#define SSI_MARK_COUNT (656)
#include "hooks-advance"
#include "hooks-advance"
#include "hooks-advance"
#include "hooks-advance"
#include "hooks-advance"
#include "hooks-advance"
#include "hooks-advance"
#include "hooks-advance"
#include "hooks-advance"
#include "hooks-advance"
#include "hooks-advance"

#if SSI_UNIQUE_COUNT != SSI_MARK_COUNT
    #error The include of suffix @E was not reached.
#endif

hook OnMarkE(a) {
    Test_Log(2);

    return 0;
}

hook OnBetween(a) {
    Test_Log(2);

    return 0;
}

hook OnBetween@1(a) {
    Test_Log(3);

    return 0;
}

hook OnBetween5(a) {
    Test_Log(4);

    return 0;
}

#undef SSI_MARK_COUNT
#define SSI_MARK_COUNT (663)
#include "hooks-advance"

#if SSI_UNIQUE_COUNT != SSI_MARK_COUNT
    #error The include of suffix @L was not reached.
#endif

hook OnMarkL(a) {
    Test_Log(2);

    return 0;
}

#include <SSI\hooks>

hook early OnMarkE(a) {
    Test_Log(1);

    return 0;
}

hook late OnMarkE(a) {
    Test_Log(3);

    return 0;
}

hook early OnMarkL(a) {
    Test_Log(1);

    return 0;
}

test HookEarlyAndLate() {
    ASSERT_EQ(CallLocalFunction("OnTiers", "i", 0), 0);
    ASSERT_LOG({1, 2, 10, 11, 20, 30, 31});
}

test HookLateReturn() {
    ASSERT_EQ(CallLocalFunction("OnTiers", "i", 2), 1);
    ASSERT_LOG({1, 2, 10, 11, 20, 30, 31});
}

test HookStopBeforeLate() {
    ASSERT_EQ(CallLocalFunction("OnTiers", "i", 1), 1);
    ASSERT_LOG({1, 2, 10});
}

test HookStopInEarly() {
    ASSERT_EQ(CallLocalFunction("OnTiers", "i", 3), 0);
    ASSERT_LOG({1, 2});
}

test HookLateOnly() {
    ASSERT_NE(funcidx("OnLateOnly"), -1);

    CallLocalFunction("OnLateOnly", "i", 0);
    ASSERT_LOG({1, 2});
}

test HookLateAfterLibrary() {
    CallLocalFunction("OnLibrary", "i", 0);
    ASSERT_LOG({40, 50, 60, 70});
}

test HookPlainOfMarkSuffix() {
    ASSERT_NE(funcidx("@1OnMarkE@E"), -1);
    ASSERT_NE(funcidx("@1OnMarkL@L"), -1);

    CallLocalFunction("OnMarkE", "i", 0);
    ASSERT_LOG({1, 2, 3});

    CallLocalFunction("OnMarkL", "i", 0);
    ASSERT_LOG({1, 2, 3});
}

test HookNameWithinAnother() {
    CallLocalFunction("OnBetween", "i", 0);
    ASSERT_LOG({1, 2, 3});

    CallLocalFunction("OnBetween5", "i", 0);
    ASSERT_LOG({4});
}

main() {
}
