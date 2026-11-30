#define SSI_TESTS
#define SSI_TEST_EXIT

#include <open.mp>
#include <SSI\test>
#include <SSI_Visual\bar>
#include <SSI\hooks>

static
    gBot = INVALID_PLAYER_ID,
    Float:gAspect,
    gShows,
    bool:gOfficial
;

hook native Float:GetPlayerCameraAspectRatio(playerid) {
    #pragma unused playerid

    return gAspect;
}

hook native bool:PlayerTextDrawShow(playerid, PlayerText:textid) {
    gShows += 1;

    return PlayerTextDrawShow(playerid, textid);
}

hook native bool:IsPlayerNPC(playerid) {
    return gOfficial ? false : IsPlayerNPC(playerid);
}

hook native bool:IsPlayerUsingOfficialClient(playerid) {
    return gOfficial || IsPlayerUsingOfficialClient(playerid);
}

hook native random(max) {
    return gOfficial ? 0 : random(max);
}

main() {
}

Box(PlayerText:textid, Float:x, Float:y, Float:width, Float:height) {
    new
        Float:gotX,
        Float:gotY,
        Float:gotWidth,
        Float:gotHeight
    ;

    PlayerTextDrawGetPos(gBot, textid, gotX, gotY);
    PlayerTextDrawGetTextSize(gBot, textid, gotWidth, gotHeight);

    ASSERT_NEAR(gotX, x, 0.001);
    ASSERT_NEAR(gotY, y, 0.001);
    ASSERT_NEAR(gotWidth, width, 0.001);
    ASSERT_NEAR(gotHeight, height, 0.001);
}

test BotConnects() {
    Test_Async(3000);
    gBot = NPC_Create("BarBot");
    ASSERT(IsPlayerConnected(gBot));
    Test_Done();
}

test ScreenAspect() {
    gAspect = 0.0;
    ASSERT_FALSE(IsPlayerScreenAspectKnown(gBot));
    ASSERT_NEAR(GetPlayerScreenAspect(gBot), 16.0 / 9.0, 0.0001);

    gAspect = 1.3333;
    ASSERT_FALSE(IsPlayerScreenAspectKnown(gBot));
    ASSERT_NEAR(GetPlayerScreenAspect(gBot), 16.0 / 9.0, 0.0001);

    gAspect = 1.7764;
    ASSERT_FALSE(IsPlayerScreenAspectKnown(gBot));

    gAspect = 1.6;
    ASSERT(IsPlayerScreenAspectKnown(gBot));
    ASSERT_NEAR(GetPlayerScreenAspect(gBot), 1.6, 0.0001);
    ASSERT_NEAR(GetPlayerColumnsForRows(gBot, 10.0), 10.0 * 640.0 / (448.0 * 1.6), 0.0001);

    ASSERT_NEAR(GetColumnsForRows(10.0, 1.6), 10.0 * 640.0 / (448.0 * 1.6), 0.0001);

    gAspect = 1.3254;
    ASSERT_NEAR(GetPlayerScreenAspect(gBot), 1.3254 + 256.0 / 255.0, 0.0001);

    gAspect = 0.0;
}

test StretchedBar() {
    new const
        Bar:barid = CreatePlayerBar(gBot, 500.0, 100.0, 100.0, 10.0, 1.5),
        Float:across = 1.5 * 640.0 / (448.0 * 16.0 / 9.0)
    ;

    ASSERT_EQ(barid, Bar:0);
    ASSERT(IsValidPlayerBar(gBot, barid));
    ASSERT_FALSE(IsPlayerBarShown(gBot, barid));
    ASSERT(ShowPlayerBar(gBot, barid));
    ASSERT(IsPlayerBarShown(gBot, barid));

    Box(PlayerText:0, 500.0, 100.0, 100.0, 10.0);
    Box(PlayerText:1, 500.0 + across, 101.5, 100.0 - across * 2.0, 7.0);
    ASSERT(IsPlayerTextDrawVisible(gBot, PlayerText:0));
    ASSERT(IsPlayerTextDrawVisible(gBot, PlayerText:1));
    ASSERT_FALSE(IsPlayerTextDrawVisible(gBot, PlayerText:2));

    ASSERT(SetPlayerBarValue(gBot, barid, 50.0));
    Box(PlayerText:2, 500.0 + across, 101.5, (100.0 - across * 2.0) * 0.5, 7.0);
    ASSERT(IsPlayerTextDrawVisible(gBot, PlayerText:2));

    gShows = 0;
    SetPlayerBarValue(gBot, barid, 50.0);
    ASSERT_EQ(gShows, 0);
    SetPlayerBarValue(gBot, barid, 60.0);
    ASSERT_EQ(gShows, 1);

    SetPlayerBarValue(gBot, barid, 0.0);
    ASSERT_FALSE(IsPlayerTextDrawVisible(gBot, PlayerText:2));

    SetPlayerBarValue(gBot, barid, 150.0);
    ASSERT_NEAR(GetPlayerBarValue(gBot, barid), 100.0, 0.0001);
    SetPlayerBarValue(gBot, barid, -5.0);
    ASSERT_NEAR(GetPlayerBarValue(gBot, barid), 0.0, 0.0001);

    ASSERT(DestroyPlayerBar(gBot, barid));
    ASSERT_FALSE(IsValidPlayerBar(gBot, barid));
    ASSERT_FALSE(DestroyPlayerBar(gBot, barid));
}

test Directions() {
    new const
        Bar:barid = CreatePlayerBar(gBot, 500.0, 100.0, 100.0, 10.0, 1.5, _, _, _, BAR_DIRECTION_LEFT),
        Float:across = 1.5 * 640.0 / (448.0 * 16.0 / 9.0),
        Float:areaX = 500.0 + across,
        Float:areaWidth = 100.0 - across * 2.0
    ;

    new
        PlayerText:fillid
    ;

    ShowPlayerBar(gBot, barid);
    SetPlayerBarValue(gBot, barid, 25.0);
    fillid = PlayerText:2;
    Box(fillid, areaX + areaWidth * 0.75, 101.5, areaWidth * 0.25, 7.0);

    SetPlayerBarDirection(gBot, barid, BAR_DIRECTION_UP);
    Box(fillid, areaX, 101.5 + 7.0 * 0.75, areaWidth, 7.0 * 0.25);
    ASSERT_EQ(_:GetPlayerBarDirection(gBot, barid), _:BAR_DIRECTION_UP);

    SetPlayerBarDirection(gBot, barid, BAR_DIRECTION_DOWN);
    Box(fillid, areaX, 101.5, areaWidth, 7.0 * 0.25);

    SetPlayerBarPadding(gBot, barid, 1.0);
    Box(fillid, areaX + across / 1.5, 102.5, areaWidth - across / 1.5 * 2.0, 5.0 * 0.25);
    ASSERT_NEAR(GetPlayerBarPadding(gBot, barid), 1.0, 0.0001);
    ASSERT_FALSE(SetPlayerBarPadding(gBot, barid, -1.0));

    SetPlayerBarBorder(gBot, barid, 0.0);
    ASSERT_FALSE(IsPlayerTextDrawVisible(gBot, PlayerText:0));
    Box(PlayerText:1, 500.0, 100.0, 100.0, 10.0);

    DestroyPlayerBar(gBot, barid);
}

test Anchors() {
    new const
        Bar:barid = CreatePlayerBar(gBot, 500.0, 100.0, 100.0, 10.0, 1.5, _, _, _, BAR_DIRECTION_RIGHT, BAR_ANCHOR_RIGHT),
        Float:scale = (16.0 / 9.0) / 1.6,
        Float:across = 1.5 * 640.0 / (448.0 * 1.6)
    ;

    gAspect = 0.0;
    ShowPlayerBar(gBot, barid);
    SetPlayerBarValue(gBot, barid, 100.0);
    Box(PlayerText:0, 500.0, 100.0, 100.0, 10.0);

    gAspect = 1.6;
    SetPlayerBarValue(gBot, barid, 50.0);
    Box(PlayerText:0, 640.0 - 140.0 * scale, 100.0, 100.0 * scale, 10.0);
    Box(PlayerText:1, 640.0 - 140.0 * scale + across, 101.5, 100.0 * scale - across * 2.0, 7.0);
    Box(PlayerText:2, 640.0 - 140.0 * scale + across, 101.5, (100.0 * scale - across * 2.0) * 0.5, 7.0);

    SetPlayerBarAnchor(gBot, barid, BAR_ANCHOR_CENTRE);
    Box(PlayerText:0, 320.0 + 180.0 * scale, 100.0, 100.0 * scale, 10.0);

    SetPlayerBarAnchor(gBot, barid, BAR_ANCHOR_LEFT);
    Box(PlayerText:0, 500.0 * scale, 100.0, 100.0 * scale, 10.0);

    SetPlayerBarAnchor(gBot, barid, BAR_ANCHOR_NONE);
    Box(PlayerText:0, 500.0, 100.0, 100.0, 10.0);
    Box(PlayerText:1, 500.0 + across, 101.5, 100.0 - across * 2.0, 7.0);

    gAspect = 0.0;
    DestroyPlayerBar(gBot, barid);
}

test Settings() {
    new const
        Bar:barid = CreatePlayerBar(gBot, 10.0, 20.0, 30.0, 40.0)
    ;

    new
        Float:a,
        Float:b,
        border,
        background,
        fill
    ;

    ASSERT_NEAR(GetPlayerBarBorder(gBot, barid), BAR_DEFAULT_BORDER, 0.0001);
    SetPlayerBarValue(gBot, barid, 50.0);
    ASSERT_FALSE(SetPlayerBarRange(gBot, barid, 5.0, 5.0));
    ASSERT(SetPlayerBarRange(gBot, barid, 0.0, 10.0));
    ASSERT_NEAR(GetPlayerBarValue(gBot, barid), 10.0, 0.0001);
    ASSERT(GetPlayerBarRange(gBot, barid, a, b));
    ASSERT_NEAR(a, 0.0, 0.0001);
    ASSERT_NEAR(b, 10.0, 0.0001);

    ASSERT(SetPlayerBarColours(gBot, barid, 0x11111111, 0x22222222, 0x33333333));
    ASSERT(GetPlayerBarColours(gBot, barid, border, background, fill));
    ASSERT_EQ(border, 0x11111111);
    ASSERT_EQ(fill, 0x33333333);
    ASSERT_EQ(PlayerTextDrawGetColour(gBot, PlayerText:1), 0x22222222);

    ASSERT(SetPlayerBarPosition(gBot, barid, 1.0, 2.0));
    ASSERT(GetPlayerBarPosition(gBot, barid, a, b));
    ASSERT_NEAR(a, 1.0, 0.0001);
    ASSERT(SetPlayerBarSize(gBot, barid, 3.0, 4.0));
    ASSERT(GetPlayerBarSize(gBot, barid, a, b));
    ASSERT_NEAR(b, 4.0, 0.0001);

    ShowPlayerBar(gBot, barid);
    ASSERT(HidePlayerBar(gBot, barid));
    ASSERT_FALSE(IsPlayerTextDrawVisible(gBot, PlayerText:0));
    ASSERT_FALSE(IsPlayerTextDrawVisible(gBot, PlayerText:2));

    DestroyPlayerBar(gBot, barid);
}

test NoBorder() {
    new const
        Bar:barid = CreatePlayerBar(gBot, 500.0, 100.0, 100.0, 10.0, 0.0),
        Float:across = 1.5 * 640.0 / (448.0 * 16.0 / 9.0)
    ;

    ShowPlayerBar(gBot, barid);
    SetPlayerBarValue(gBot, barid, 100.0);
    Box(PlayerText:0, 500.0, 100.0, 100.0, 10.0);
    Box(PlayerText:1, 500.0, 100.0, 100.0, 10.0);
    ASSERT(IsPlayerTextDrawVisible(gBot, PlayerText:1));

    ASSERT(SetPlayerBarBorder(gBot, barid, 1.5));
    ASSERT_FALSE(IsPlayerTextDrawVisible(gBot, PlayerText:0));
    ASSERT_FALSE(IsPlayerTextDrawVisible(gBot, PlayerText:1));
    Box(PlayerText:2, 500.0, 100.0, 100.0, 10.0);
    Box(PlayerText:3, 500.0 + across, 101.5, 100.0 - across * 2.0, 7.0);
    Box(PlayerText:4, 500.0 + across, 101.5, 100.0 - across * 2.0, 7.0);
    ASSERT(IsPlayerTextDrawVisible(gBot, PlayerText:2));
    ASSERT(IsPlayerTextDrawVisible(gBot, PlayerText:4));

    ASSERT(SetPlayerBarBorder(gBot, barid, 0.0));
    ASSERT_FALSE(IsPlayerTextDrawVisible(gBot, PlayerText:2));
    Box(PlayerText:3, 500.0, 100.0, 100.0, 10.0);

    DestroyPlayerBar(gBot, barid);
}

test CreateColours() {
    new const
        Bar:barid = CreatePlayerBar(gBot, 10.0, 20.0, 30.0, 40.0, 2.0, 0x01020304, 0x05060708, 0x090A0B0C)
    ;

    new
        border,
        background,
        fill
    ;

    ASSERT(GetPlayerBarColours(gBot, barid, border, background, fill));
    ASSERT_EQ(border, 0x01020304);
    ASSERT_EQ(background, 0x05060708);
    ASSERT_EQ(fill, 0x090A0B0C);
    ASSERT_EQ(PlayerTextDrawGetColour(gBot, PlayerText:2), 0x090A0B0C);
    DestroyPlayerBar(gBot, barid);

    new const
        Bar:plainid = CreatePlayerBar(gBot, 10.0, 20.0, 30.0, 40.0)
    ;

    GetPlayerBarColours(gBot, plainid, border, background, fill);
    ASSERT_EQ(border, 0x000000FF);
    ASSERT_EQ(background, 0x5A0C0EFF);
    ASSERT_EQ(fill, 0xB4191DFF);
    DestroyPlayerBar(gBot, plainid);
}

test WidescreenFix() {
    new const
        Bar:barid = CreatePlayerBar(gBot, 500.0, 100.0, 100.0, 10.0, 1.5, _, _, _, BAR_DIRECTION_RIGHT, BAR_ANCHOR_RIGHT),
        Float:scale = (16.0 / 9.0) / 1.3333
    ;

    gAspect = 1.3333;
    ShowPlayerBar(gBot, barid);
    SetPlayerBarValue(gBot, barid, 100.0);
    ASSERT_EQ(_:GetPlayerWidescreenFix(gBot), _:SCREEN_FIX_UNKNOWN);
    Box(PlayerText:0, 500.0, 100.0, 100.0, 10.0);

    gOfficial = true;
    CallLocalFunction("OnPlayerConnect", "i", gBot);
    gOfficial = false;

    CallLocalFunction("OnClientCheckResponse", "iiii", gBot, 0x5, 0x589348 - 4, 200);
    ASSERT_EQ(_:GetPlayerWidescreenFix(gBot), _:SCREEN_FIX_UNKNOWN);

    CallLocalFunction("OnClientCheckResponse", "iiii", gBot, 0x5, 0x589348, 200);
    ASSERT_EQ(_:GetPlayerWidescreenFix(gBot), _:SCREEN_FIX_PRESENT);
    ASSERT(IsPlayerScreenAspectKnown(gBot));
    ASSERT_NEAR(GetPlayerScreenAspect(gBot), 1.3333, 0.0001);
    Box(PlayerText:0, 640.0 - 140.0 * scale, 100.0, 100.0 * scale, 10.0);

    gAspect = 1.7764;
    ASSERT_NEAR(GetPlayerScreenAspect(gBot), 1.7764, 0.0001);

    gOfficial = true;
    CallLocalFunction("OnPlayerConnect", "i", gBot);
    gOfficial = false;

    CallLocalFunction("OnClientCheckResponse", "iiii", gBot, 0x5, 0x589348, 4);
    ASSERT_EQ(_:GetPlayerWidescreenFix(gBot), _:SCREEN_FIX_ABSENT);
    gAspect = 1.6;
    ASSERT_FALSE(IsPlayerScreenAspectKnown(gBot));

    CallLocalFunction("OnPlayerConnect", "i", gBot);
    gAspect = 0.0;
    DestroyPlayerBar(gBot, barid);
}

test Limits() {
    new
        Bar:barids[16]
    ;

    for (new i; i != sizeof (barids); ++i) {
        barids[i] = CreatePlayerBar(gBot, 0.0, 0.0, 10.0, 10.0, 1.5);
        ASSERT_NE(barids[i], INVALID_BAR_ID);
    }

    ASSERT_EQ(CreatePlayerBar(gBot, 0.0, 0.0, 10.0, 10.0, 1.5), INVALID_BAR_ID);
    ASSERT_EQ(CreatePlayerBar(INVALID_PLAYER_ID, 0.0, 0.0, 10.0, 10.0, 1.5), INVALID_BAR_ID);
    ASSERT_EQ(CreatePlayerBar(gBot, 0.0, 0.0, 10.0, 10.0, -1.0), INVALID_BAR_ID);
    ASSERT_FALSE(SetPlayerBarValue(gBot, INVALID_BAR_ID, 1.0));
    ASSERT_FALSE(ShowPlayerBar(INVALID_PLAYER_ID, Bar:0));

    CallLocalFunction("OnPlayerDisconnect", "ii", gBot, 0);
    ASSERT_FALSE(IsValidPlayerBar(gBot, barids[0]));
    CallLocalFunction("OnPlayerConnect", "i", gBot);
}
