#define SSI_TESTS
#define SSI_TEST_EXIT

#include <open.mp>
#include <SSI\reset>
#include <SSI\test>
#include <SSI\hooks>

static
    gOwner[MAX_PLAYERS],
    gReset[MAX_PLAYERS],
    gResetAtInit,
    gSeenAtInit,
    gSeenConnecting,
    gSeenLeaving,
    gBot = INVALID_PLAYER_ID
;

hook OnPlayerReset(playerid) {
    gOwner[playerid] = -1;
    ++gReset[playerid];

    return 0;
}

hook OnGameModeInit() {
    gSeenAtInit = gOwner[0];

    for (new playerid; playerid != MAX_PLAYERS; ++playerid) {
        gResetAtInit += gReset[playerid];
        gReset[playerid] = 0;
        gOwner[playerid] = 5;
    }

    return 1;
}

hook OnPlayerConnect(playerid) {
    gSeenConnecting = gOwner[playerid];
    gOwner[playerid] = 7;

    return 1;
}

hook OnPlayerDisconnect(playerid, reason) {
    Test_Log(gOwner[playerid]);

    return 1;
}

public OnPlayerDisconnect(playerid, reason) {
    gSeenLeaving = gOwner[playerid];

    return 1;
}

test EveryIdAtTheStart() {
    ASSERT_EQ(gSeenAtInit, -1);
    ASSERT_EQ(gResetAtInit, MAX_PLAYERS);
}

forward @Connected();
public @Connected() {
    ASSERT_EQ(gSeenConnecting, -1);
    ASSERT_EQ(gOwner[gBot], 7);
    ASSERT_EQ(gReset[gBot], 1);
    Kick(gBot);
    SetTimer("@Left", 400, false);
}

forward @Left();
public @Left() {
    ASSERT_LOG({7});
    ASSERT_EQ(gSeenLeaving, 7);
    ASSERT_EQ(gOwner[gBot], -1);
    ASSERT_EQ(gReset[gBot], 2);
    Test_Done();
}

test ConnectAndLeave() {
    Test_Async(5000);

    #if defined _INC_open_mp
        NPC_Create("Bot");
    #else
        ConnectNPC("Bot", "idle");
    #endif
}

hook OnPlayerConnect@Bot(playerid) {
    gBot = playerid;
    SetTimer("@Connected", 200, false);

    return 1;
}

main() {
}
