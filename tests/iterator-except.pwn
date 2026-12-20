#define SSI_TESTS
#define SSI_TEST_EXIT

#include <open.mp>
#include <SSI\iterator>
#include <SSI\test>
#include <SSI\hooks>

static
    gFirst = INVALID_PLAYER_ID,
    gSecond = INVALID_PLAYER_ID,
    gConnected
;

test BotsConnect() {
    Test_Async(5000);
    gFirst = NPC_Create("ExceptFirst");
    gSecond = NPC_Create("ExceptSecond");
}

hook OnPlayerConnect(playerid) {
    if (++gConnected == 2) {
        Test_Done();
    }

    return 1;
}

test CharacterExceptLeavesOneOut() {
    new
        walked,
        seen = INVALID_PLAYER_ID
    ;

    foreach (new otherid : CharacterExcept(gFirst)) {
        seen = otherid;
        walked += 1;
    }

    ASSERT_EQ(walked, 1);
    ASSERT_EQ(seen, gSecond);
}

test PlayerExceptSkipsBots() {
    new
        walked
    ;

    foreach (new otherid : PlayerExcept(gFirst)) {
        walked += 1;
    }

    ASSERT_EQ(walked, 0);
}

test NestedExceptKeepsEachLoop() {
    new
        pairs
    ;

    foreach (new outer : CharacterExcept(INVALID_PLAYER_ID)) {
        foreach (new inner : CharacterExcept(outer)) {
            ASSERT_NE(inner, outer);
            pairs += 1;
        }
    }

    ASSERT_EQ(pairs, 2);
}

main() {
}
