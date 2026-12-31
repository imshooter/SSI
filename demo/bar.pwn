#include <open.mp>
#include <SSI_Visual\bar>
#include <SSI\hooks>

/**
 * Bar animation probe for the GIFs of the wiki: three scenes in turn on a
 * light backdrop, horizontal bars, vertical bars and a cross of the four
 * directions, each value moving on a sine wave of BARGIF_PERIOD milliseconds.
 */

#define BARGIF_PERIOD (4000)
#define BARGIF_STEP (20)
#define BARGIF_SCENE_TIME (7000)
#define BARGIF_SCENES (3)
#define BARGIF_BARS (4)

forward @Probe_Spawn(playerid);
forward @Probe_Step(playerid);
forward @Probe_Scene(playerid);

static const gFills[BARGIF_BARS] = { 0x9B30FFFF, 0x00B4FFFF, 0xD4D400FF, 0xD8D8FFFF };
static const gBackgrounds[BARGIF_BARS] = { 0x3A0F5EFF, 0x003A5CFF, 0x4A4A00FF, 0x50505EFF };

static
    Bar:gBars[BARGIF_SCENES][BARGIF_BARS],
    gScene = -1,
    gStart
;

main() {}

public OnPlayerRequestClass(playerid, classid) {
    SetSpawnInfo(playerid, NO_TEAM, 0, 1900.0, -2440.0, 13.6, 270.0);
    SetTimerEx("@Probe_Spawn", 500, false, "i", playerid);

    return 1;
}

public @Probe_Spawn(playerid) {
    SpawnPlayer(playerid);

    return 0;
}

public OnPlayerSpawn(playerid) {
    new const
        PlayerText:backdropid = CreatePlayerTextDraw(playerid, 0.0, 0.0, "LD_DUAL:white")
    ;

    PlayerTextDrawFont(playerid, backdropid, TEXT_DRAW_FONT_SPRITE_DRAW);
    PlayerTextDrawTextSize(playerid, backdropid, 640.0, 448.0);
    PlayerTextDrawColour(playerid, backdropid, 0xFFF6D8FF);
    PlayerTextDrawShow(playerid, backdropid);

    gBars[0][0] = CreatePlayerBar(playerid, 200.0, 200.0, 118.0, 8.0, 1.5, _, gBackgrounds[0], gFills[0]);
    gBars[0][1] = CreatePlayerBar(playerid, 322.0, 200.0, 118.0, 8.0, 1.5, _, gBackgrounds[1], gFills[1]);
    gBars[0][2] = CreatePlayerBar(playerid, 200.0, 212.0, 118.0, 8.0, 1.5, _, gBackgrounds[3], gFills[3], BAR_DIRECTION_LEFT);
    gBars[0][3] = CreatePlayerBar(playerid, 322.0, 212.0, 118.0, 8.0, 1.5, _, gBackgrounds[2], gFills[2], BAR_DIRECTION_LEFT);

    gBars[1][0] = CreatePlayerBar(playerid, 272.0, 160.0, 12.0, 110.0, 1.5, _, gBackgrounds[1], gFills[1], BAR_DIRECTION_UP);
    gBars[1][1] = CreatePlayerBar(playerid, 296.0, 160.0, 12.0, 110.0, 1.5, _, gBackgrounds[2], gFills[2], BAR_DIRECTION_DOWN);
    gBars[1][2] = CreatePlayerBar(playerid, 320.0, 160.0, 12.0, 110.0, 1.5, _, gBackgrounds[0], gFills[0], BAR_DIRECTION_UP);
    gBars[1][3] = CreatePlayerBar(playerid, 344.0, 160.0, 12.0, 110.0, 1.5, _, gBackgrounds[3], gFills[3], BAR_DIRECTION_DOWN);

    gBars[2][0] = CreatePlayerBar(playerid, 314.0, 160.0, 12.0, 58.0, 1.5, _, gBackgrounds[2], gFills[2], BAR_DIRECTION_UP);
    gBars[2][1] = CreatePlayerBar(playerid, 314.0, 230.0, 12.0, 58.0, 1.5, _, gBackgrounds[0], gFills[0], BAR_DIRECTION_DOWN);
    gBars[2][2] = CreatePlayerBar(playerid, 238.0, 218.0, 70.0, 12.0, 1.5, _, gBackgrounds[1], gFills[1], BAR_DIRECTION_LEFT);
    gBars[2][3] = CreatePlayerBar(playerid, 332.0, 218.0, 70.0, 12.0, 1.5, _, gBackgrounds[3], gFills[3], BAR_DIRECTION_RIGHT);

    for (new i; i != 20; ++i) {
        SendClientMessage(playerid, -1, " ");
    }

    gStart = GetTickCount();
    SetTimerEx("@Probe_Step", BARGIF_STEP, true, "i", playerid);
    SetTimerEx("@Probe_Scene", 1500, false, "i", playerid);
    print("[probe] shown");

    return 1;
}

public @Probe_Scene(playerid) {
    if (gScene != -1) {
        for (new i; i != BARGIF_BARS; ++i) {
            HidePlayerBar(playerid, gBars[gScene][i]);
        }
    }

    if (++gScene == BARGIF_SCENES) {
        print("[probe] done");

        return 0;
    }

    for (new i; i != BARGIF_BARS; ++i) {
        ShowPlayerBar(playerid, gBars[gScene][i]);
    }

    printf("[probe] scene %i", gScene);
    SetTimerEx("@Probe_Scene", BARGIF_SCENE_TIME, false, "i", playerid);

    return 0;
}

public @Probe_Step(playerid) {
    if (gScene == -1 || gScene == BARGIF_SCENES) {
        return 0;
    }

    new const
        Float:turn = float((GetTickCount() - gStart) % BARGIF_PERIOD) / BARGIF_PERIOD * 360.0
    ;

    for (new i; i != BARGIF_BARS; ++i) {
        SetPlayerBarValue(playerid, gBars[gScene][i], 50.0 + 50.0 * floatsin(turn + 90.0 * i, degrees));
    }

    return 0;
}
