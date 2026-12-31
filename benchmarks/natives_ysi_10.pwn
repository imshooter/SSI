#define BENCH_SIDE "YSI"

#include <open.mp>
#define _FOREACH_NO_TEST
#include <YSI_Coding\y_hooks>
#include "bench.inc"

#define HOOKS (10)

new
    gHits
;

#include <YSI_Coding\y_hooks>

hook native SetPlayerHealth(playerid, Float:health) {
    ++gHits;

    return continue(playerid, health);
}

#include <YSI_Coding\y_hooks>

hook native SetPlayerHealth(playerid, Float:health) {
    ++gHits;

    return continue(playerid, health);
}

#include <YSI_Coding\y_hooks>

hook native SetPlayerHealth(playerid, Float:health) {
    ++gHits;

    return continue(playerid, health);
}

#include <YSI_Coding\y_hooks>

hook native SetPlayerHealth(playerid, Float:health) {
    ++gHits;

    return continue(playerid, health);
}

#include <YSI_Coding\y_hooks>

hook native SetPlayerHealth(playerid, Float:health) {
    ++gHits;

    return continue(playerid, health);
}

#include <YSI_Coding\y_hooks>

hook native SetPlayerHealth(playerid, Float:health) {
    ++gHits;

    return continue(playerid, health);
}

#include <YSI_Coding\y_hooks>

hook native SetPlayerHealth(playerid, Float:health) {
    ++gHits;

    return continue(playerid, health);
}

#include <YSI_Coding\y_hooks>

hook native SetPlayerHealth(playerid, Float:health) {
    ++gHits;

    return continue(playerid, health);
}

#include <YSI_Coding\y_hooks>

hook native SetPlayerHealth(playerid, Float:health) {
    ++gHits;

    return continue(playerid, health);
}

#include <YSI_Coding\y_hooks>

hook native SetPlayerHealth(playerid, Float:health) {
    ++gHits;

    return continue(playerid, health);
}

Setup() {
}

Run() {
    gHits = 0;
    SetPlayerHealth(0, 50.0);
    Bench_Check("native hooks run", gHits, HOOKS);

    Bench_Begin();

    do {
        for (new i; i != BENCH_BATCH; ++i) {
            SetPlayerHealth(0, 50.0);
        }
    } while (Bench_Next(BENCH_BATCH));

    Bench_End("natives", "native with 10 hooks");
}

First() {
}

main() {
}

forward @Bench();
public @Bench() {
    if (gBenchRound == 0) {
        First();
        gBenchQuiet = true;
        Run();
        gBenchQuiet = false;
    } else {
        Bench_Calibrate();
        Run();
    }

    if (++gBenchRound > BENCH_ROUNDS) {
        Bench_Done();
    } else {
        SetTimer("@Bench", 500, false);
    }
}

public OnGameModeInit() {
    Setup();
    SetTimer("@Bench", 1000, false);

    return 1;
}
