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
    CallLocalFunction("OnPlayerScreenAspectChange", "if", gBot, 1.6);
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

AnswerBytes(address, value, first, last) {
    for (new i = first; i <= last; ++i) {
        CallLocalFunction("OnClientCheckResponse", "iiii", gBot, 0x5, address + i - 8, (value >>> (i * 8)) & 0xCC);
    }
}

AnswerFix(pointer) {
    AnswerBytes(0x589348, pointer, 0, 3);
}

test WidescreenFix() {
    gOfficial = true;
    CallLocalFunction("OnPlayerConnect", "i", gBot);
    gOfficial = false;

    new const
        Bar:barid = CreatePlayerBar(gBot, 500.0, 100.0, 100.0, 10.0, 1.5, .direction = BAR_DIRECTION_RIGHT, .anchor = BAR_ANCHOR_RIGHT),
        Float:scale = (16.0 / 9.0) / 1.3333
    ;

    gAspect = 1.3333;
    ShowPlayerBar(gBot, barid);
    SetPlayerBarValue(gBot, barid, 100.0);
    ASSERT_EQ(_:GetPlayerWidescreenFix(gBot), _:SCREEN_FIX_UNKNOWN);
    Box(PlayerText:0, 500.0, 100.0, 100.0, 10.0);

    CallLocalFunction("OnClientCheckResponse", "iiii", gBot, 0x5, 0x589348 - 4, 0x40);
    ASSERT_EQ(_:GetPlayerWidescreenFix(gBot), _:SCREEN_FIX_UNKNOWN);

    AnswerFix(0x72AE8940);
    ASSERT_EQ(_:GetPlayerWidescreenFix(gBot), _:SCREEN_FIX_PRESENT);
    ASSERT(IsPlayerScreenAspectKnown(gBot));
    ASSERT_NEAR(GetPlayerScreenAspect(gBot), 1.3333, 0.0001);
    Box(PlayerText:0, 640.0 - 140.0 * scale, 100.0, 100.0 * scale, 10.0);
    DestroyPlayerBar(gBot, barid);

    gAspect = 1.7764;
    ASSERT_NEAR(GetPlayerScreenAspect(gBot), 1.7764, 0.0001);

    gOfficial = true;
    CallLocalFunction("OnPlayerConnect", "i", gBot);
    gOfficial = false;

    AnswerFix(0x859524);
    ASSERT_EQ(_:GetPlayerWidescreenFix(gBot), _:SCREEN_FIX_ABSENT);
    gAspect = 1.6;
    ASSERT_FALSE(IsPlayerScreenAspectKnown(gBot));

    gOfficial = true;
    CallLocalFunction("OnPlayerConnect", "i", gBot);
    gOfficial = false;

    AnswerFix(0x728B8940);
    ASSERT_EQ(_:GetPlayerWidescreenFix(gBot), _:SCREEN_FIX_PRESENT);
    ASSERT(IsPlayerScreenAspectKnown(gBot));

    CallLocalFunction("OnPlayerConnect", "i", gBot);
    gAspect = 0.0;
}

/**
 * The game's font is at 0.5 by 1.0 canvas units and its last print, the HUD's,
 * at 0.55 by 1.1, both made as the game makes them. A stale print holds the
 * 0.37 by 1.53 of a textdraw, as a reconnection may keep, and a stale font
 * too, as a mod drawing text each frame would make it.
 */
AnswerScreen(width, height, fix, Float:scale = 0.8, bool:fixLast = false, stale = 0) {
    new const
        Float:column = float(width) * (1.0 / 640.0),
        Float:row = float(height) * (((fix == 4) ? 1.0 : scale) * (1.0 / 448.0)),
        Float:printWidth = (fix == 4) ? column * ((stale != 0) ? 0.37 : 0.55) : row * ((stale != 0) ? 1.53 : 1.1) * 0.5,
        Float:printHeight = row * ((stale != 0) ? 1.53 : 1.1),
        Float:fontWidth = (stale == 2) ? printWidth : (fix == 4) ? column * 0.5 : row * 0.5,
        Float:fontHeight = (stale == 2) ? printHeight : row
    ;

    gOfficial = true;
    CallLocalFunction("OnPlayerConnect", "i", gBot);
    gOfficial = false;

    if (!fixLast) {
        AnswerFix((fix == 4) ? 0x859524 : 0x728B8940);
    }

    AnswerBytes(0xC17044, width, 0, 1);
    AnswerBytes(0xC17048, height, 0, 1);
    AnswerBytes(0xC3EFA4, _:((fix == 4) ? 16.0 / 9.0 : float(width) / float(height)), 0, 3);
    AnswerBytes(0xC71A64, _:fontWidth, 0, 3);
    AnswerBytes(0xC71A68, _:fontHeight, 0, 3);
    AnswerBytes(0xC71AAC, _:printWidth, 0, 3);
    AnswerBytes(0xC71AB0, _:printHeight, 0, 3);

    if (fixLast) {
        AnswerFix((fix == 4) ? 0x859524 : 0x728B8940);
    }
}

ExpectScreen(width, height, fix, Float:scale, Float:aspect, foundWidth, foundHeight, SCREEN_SIZE:source, stale = 0) {
    new
        gotWidth,
        gotHeight
    ;

    gAspect = aspect;
    AnswerScreen(width, height, fix, scale, false, stale);

    if (source == SCREEN_SIZE_UNKNOWN) {
        ASSERT_FALSE(GetPlayerScreenSize(gBot, gotWidth, gotHeight));
    } else {
        ASSERT(GetPlayerScreenSize(gBot, gotWidth, gotHeight));
    }

    ASSERT_EQ(gotWidth, foundWidth);
    ASSERT_EQ(gotHeight, foundHeight);
    ASSERT_EQ(_:GetPlayerScreenSizeSource(gBot), _:source);
}

test ScreenSizeCases() {
    new const
        Float:wide = 1.0 + 198.0 / 255.0
    ;

    ExpectScreen(2560, 1440, 200, 0.8, wide, 2560, 1440, SCREEN_SIZE_GUESSED);
    ExpectScreen(1920, 1080, 200, 0.8, wide, 1920, 1080, SCREEN_SIZE_READ);
    ExpectScreen(1500, 844, 200, 0.8, wide, 1500, 844, SCREEN_SIZE_READ);
    ExpectScreen(900, 1600, 200, 0.8, 1.0 + 145.0 / 255.0, 900, 1600, SCREEN_SIZE_READ);
    ExpectScreen(900, 1600, 200, 0.8, 1.0 + 145.0 / 255.0, 900, 1600, SCREEN_SIZE_READ, 1);
    ExpectScreen(1920, 1080, 200, 1.0, wide, 1920, 1080, SCREEN_SIZE_READ);
    ExpectScreen(1920, 1080, 200, 0.9, wide, 1920, 1080, SCREEN_SIZE_READ);
    ExpectScreen(2048, 1152, 4, 1.0, wide, 2048, 1152, SCREEN_SIZE_READ);
    ExpectScreen(1366, 768, 4, 1.0, wide, 1366, 768, SCREEN_SIZE_READ);
    ExpectScreen(1366, 768, 4, 1.0, wide, 1366, 768, SCREEN_SIZE_READ, 1);
    ExpectScreen(800, 600, 4, 1.0, 1.3333, 800, 600, SCREEN_SIZE_READ);
    ExpectScreen(1024, 768, 4, 1.0, 1.3333, 1024, 768, SCREEN_SIZE_READ);

    new
        widths[4],
        heights[4]
    ;

    ASSERT_EQ(GetPlayerUsualScreenSizes(gBot, widths, heights), 1);
    ASSERT_EQ(widths[0], 1024);
    ASSERT_EQ(heights[0], 768);

    ExpectScreen(1024, 768, 4, 1.0, 1.3333, 1024, 768, SCREEN_SIZE_READ, 1);
    ExpectScreen(1024, 768, 4, 1.0, 1.3333, 1024, 768, SCREEN_SIZE_GUESSED, 2);
    ASSERT_EQ(GetPlayerUsualScreenSizes(gBot, widths, heights), 3);
    ASSERT_EQ(widths[0], 1024);
    ASSERT_EQ(widths[1], 1280);

    ASSERT(SetPlayerScreenSize(gBot, 1280, 768));
    ASSERT_EQ(_:GetPlayerScreenSizeSource(gBot), _:SCREEN_SIZE_SET);

    gAspect = wide;
    AnswerScreen(2560, 1440, 200, 0.8);
    ASSERT_EQ(GetPlayerUsualScreenSizes(gBot, widths, heights), 2);
    ASSERT_EQ(widths[0], 2560);

    AnswerScreen(1920, 1080, 200, 0.8, true);
    ASSERT(GetPlayerScreenSize(gBot));
    ASSERT_EQ(_:GetPlayerScreenSizeSource(gBot), _:SCREEN_SIZE_READ);

    CallLocalFunction("OnPlayerConnect", "i", gBot);
    ASSERT_EQ(_:GetPlayerScreenSizeSource(gBot), _:SCREEN_SIZE_UNKNOWN);
    ASSERT_EQ(GetPlayerUsualScreenSizes(gBot, widths, heights), 0);
    gAspect = 0.0;
}

test ScreenSize() {
    new
        width,
        height
    ;

    gAspect = 1.3333;
    AnswerScreen(1600, 900, 4);
    ASSERT(GetPlayerScreenSize(gBot, width, height));
    ASSERT_EQ(width, 1600);
    ASSERT_EQ(height, 900);
    ASSERT_NEAR(GetPlayerScreenAspect(gBot), 1600.0 / 900.0, 0.00001);
    ASSERT(IsPlayerScreenAspectKnown(gBot));

    new const
        Bar:barid = CreatePlayerBar(gBot, 500.0, 100.0, 100.0, 10.0, 1.5),
        Float:across = 2.5,
        Float:down = 900.0 / 448.0
    ;

    ShowPlayerBar(gBot, barid);
    SetPlayerBarValue(gBot, barid, 100.0);
    Box(PlayerText:0, (1250.0 - BAR_PIXEL_EDGE) / across, (201.0 - BAR_PIXEL_EDGE) / down, 250.0 / across, 20.0 / down);
    Box(PlayerText:1, (1253.0 - BAR_PIXEL_EDGE) / across, (204.0 - BAR_PIXEL_EDGE) / down, 244.0 / across, 14.0 / down);
    Box(PlayerText:2, (1253.0 - BAR_PIXEL_EDGE) / across, (204.0 - BAR_PIXEL_EDGE) / down, 244.0 / across, 14.0 / down);
    DestroyPlayerBar(gBot, barid);

    AnswerScreen(1024, 768, 4, 1.0, false, 2);
    ASSERT_EQ(_:GetPlayerScreenSizeSource(gBot), _:SCREEN_SIZE_GUESSED);
    ASSERT_FALSE(SetPlayerScreenSize(gBot, 1600, 900));
    ASSERT(SetPlayerScreenSize(gBot, 1280, 768));
    ASSERT(GetPlayerScreenSize(gBot, width, height));
    ASSERT_EQ(width, 1280);

    gAspect = 1.6;
    AnswerScreen(1680, 1050, 200);
    ASSERT(GetPlayerScreenSize(gBot, width, height));
    ASSERT_EQ(width, 1680);
    ASSERT_EQ(height, 1050);

    gAspect = 1.7764;
    AnswerScreen(1600, 900, 200);
    ASSERT(GetPlayerScreenSize(gBot, width, height));
    ASSERT_EQ(width, 1600);
    ASSERT_EQ(height, 900);

    CallLocalFunction("OnPlayerConnect", "i", gBot);
    gAspect = 0.0;
}

Pixels(PlayerText:textid, x, y, width, height) {
    Box(textid, (float(x) - BAR_PIXEL_EDGE) / 2.5, (float(y) - BAR_PIXEL_EDGE) / (900.0 / 448.0), float(width) / 2.5, float(height) / (900.0 / 448.0));
}

test OnlyWhatChanged() {
    gAspect = 1.3333;
    AnswerScreen(1600, 900, 4);

    new const
        Bar:barid = CreatePlayerBar(gBot, 500.0, 100.0, 100.0, 10.0, 1.5)
    ;

    ShowPlayerBar(gBot, barid);
    SetPlayerBarValue(gBot, barid, 50.0);
    Pixels(PlayerText:2, 1253, 204, 122, 14);

    gShows = 0;
    SetPlayerBarValue(gBot, barid, 50.1);
    ASSERT_EQ(gShows, 0);
    SetPlayerBarValue(gBot, barid, 50.3);
    ASSERT_EQ(gShows, 1);
    Pixels(PlayerText:2, 1253, 204, 123, 14);

    gShows = 0;
    SetPlayerBarValue(gBot, barid, 0.01);
    Pixels(PlayerText:2, 1253, 204, 1, 14);
    ASSERT_EQ(gShows, 1);
    SetPlayerBarRange(gBot, barid, 0.0, 0.02);
    ASSERT_EQ(gShows, 2);
    Pixels(PlayerText:2, 1253, 204, 122, 14);
    SetPlayerBarDirection(gBot, barid, BAR_DIRECTION_LEFT);
    ASSERT_EQ(gShows, 3);
    Pixels(PlayerText:2, 1375, 204, 122, 14);
    SetPlayerBarDirection(gBot, barid, BAR_DIRECTION_UP);
    Pixels(PlayerText:2, 1253, 211, 244, 7);

    gShows = 0;
    SetPlayerBarColours(gBot, barid, BAR_DEFAULT_BORDER_COLOUR, 0x112233FF, BAR_DEFAULT_FILL_COLOUR);
    ASSERT_EQ(gShows, 1);
    SetPlayerBarColours(gBot, barid, BAR_DEFAULT_BORDER_COLOUR, 0x112233FF, BAR_DEFAULT_FILL_COLOUR);
    ASSERT_EQ(gShows, 1);
    SetPlayerBarValue(gBot, barid, 0.0);
    SetPlayerBarColours(gBot, barid, BAR_DEFAULT_BORDER_COLOUR, 0x112233FF, 0x445566FF);
    ASSERT_EQ(gShows, 1);
    ASSERT_FALSE(IsPlayerTextDrawVisible(gBot, PlayerText:2));

    HidePlayerBar(gBot, barid);
    gShows = 0;
    SetPlayerBarRange(gBot, barid, 0.0, 10.0);
    SetPlayerBarValue(gBot, barid, 5.0);
    SetPlayerBarDirection(gBot, barid, BAR_DIRECTION_RIGHT);
    SetPlayerBarColours(gBot, barid, 0x010203FF, 0x040506FF, 0x070809FF);
    ASSERT_EQ(gShows, 0);
    ShowPlayerBar(gBot, barid);
    ASSERT_EQ(gShows, 3);
    Pixels(PlayerText:2, 1253, 204, 122, 14);

    DestroyPlayerBar(gBot, barid);
}

test MovedAndResized() {
    new const
        Bar:barid = CreatePlayerBar(gBot, 500.0, 100.0, 100.0, 10.0, 1.5)
    ;

    new
        Float:x,
        Float:y,
        Float:width,
        Float:height
    ;

    SetPlayerBarValue(gBot, barid, 100.0);
    ShowPlayerBar(gBot, barid);

    gShows = 0;
    ASSERT(SetPlayerBarBox(gBot, barid, 100.0, 100.0, 50.0, 10.0));
    ASSERT_EQ(gShows, 3);
    Pixels(PlayerText:0, 250, 201, 125, 20);
    Pixels(PlayerText:2, 253, 204, 119, 14);

    ASSERT(SetPlayerBarBox(gBot, barid, 100.1, 100.0, 50.0, 10.0, false));
    Box(PlayerText:0, 100.1 - BAR_PIXEL_SLACK / 2.5, 100.0 - BAR_PIXEL_SLACK / (900.0 / 448.0), 50.0, 20.0 / (900.0 / 448.0));

    GetPlayerBarPosition(gBot, barid, x, y);
    GetPlayerBarSize(gBot, barid, width, height);
    ASSERT_NEAR(x, 100.1, 0.0001);
    ASSERT_NEAR(y, 100.0, 0.0001);
    ASSERT_NEAR(width, 50.0, 0.0001);
    ASSERT_NEAR(height, 10.0, 0.0001);

    ASSERT(DestroyPlayerBar(gBot, barid));
    ASSERT_FALSE(SetPlayerBarBox(gBot, barid, 100.0, 100.0, 50.0, 10.0));
}

test ThinBars() {
    new const
        Bar:barid = CreatePlayerBar(gBot, 100.0, 100.0, 100.0, 4.0, 1.5)
    ;

    SetPlayerBarPadding(gBot, barid, 1.0);
    SetPlayerBarValue(gBot, barid, 100.0);
    ShowPlayerBar(gBot, barid);
    Pixels(PlayerText:0, 250, 201, 250, 8);
    Pixels(PlayerText:1, 253, 204, 244, 2);
    Pixels(PlayerText:2, 253, 204, 244, 2);

    SetPlayerBarSize(gBot, barid, 100.0, 0.5);
    Pixels(PlayerText:0, 250, 201, 250, 1);
    Pixels(PlayerText:1, 250, 201, 250, 1);
    Pixels(PlayerText:2, 250, 201, 250, 1);

    SetPlayerBarSize(gBot, barid, 0.1, 0.1);
    Pixels(PlayerText:2, 250, 201, 1, 1);
    DestroyPlayerBar(gBot, barid);

    gAspect = 0.0;
    CallLocalFunction("OnPlayerConnect", "i", gBot);

    new const
        Bar:unknownid = CreatePlayerBar(gBot, 100.0, 100.0, 100.0, 3.0, 2.0),
        Float:across = 640.0 / (448.0 * 16.0 / 9.0)
    ;

    ShowPlayerBar(gBot, unknownid);
    Box(PlayerText:0, 100.0, 100.0, 100.0, 3.0);
    Box(PlayerText:1, 100.0 + across, 101.0, 100.0 - across * 2.0, 1.0);
    DestroyPlayerBar(gBot, unknownid);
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
    CallLocalFunction("OnPlayerConnect", "i", gBot);
    ASSERT_FALSE(IsValidPlayerBar(gBot, barids[0]));
}
