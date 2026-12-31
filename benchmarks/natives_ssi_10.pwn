#define BENCH_SIDE "SSI"

#include <open.mp>
#include <SSI\hooks>
#include "bench.inc"

#define HOOKS (10)

new
    gHits
;

hook native SetPlayerHealth@0(playerid, Float:health) {
    ++gHits;

    return SetPlayerHealth(playerid, health);
}

hook native SetPlayerHealth@1(playerid, Float:health) {
    ++gHits;

    return SetPlayerHealth(playerid, health);
}

hook native SetPlayerHealth@2(playerid, Float:health) {
    ++gHits;

    return SetPlayerHealth(playerid, health);
}

hook native SetPlayerHealth@3(playerid, Float:health) {
    ++gHits;

    return SetPlayerHealth(playerid, health);
}

hook native SetPlayerHealth@4(playerid, Float:health) {
    ++gHits;

    return SetPlayerHealth(playerid, health);
}

hook native SetPlayerHealth@5(playerid, Float:health) {
    ++gHits;

    return SetPlayerHealth(playerid, health);
}

hook native SetPlayerHealth@6(playerid, Float:health) {
    ++gHits;

    return SetPlayerHealth(playerid, health);
}

hook native SetPlayerHealth@7(playerid, Float:health) {
    ++gHits;

    return SetPlayerHealth(playerid, health);
}

hook native SetPlayerHealth@8(playerid, Float:health) {
    ++gHits;

    return SetPlayerHealth(playerid, health);
}

hook native SetPlayerHealth@9(playerid, Float:health) {
    ++gHits;

    return SetPlayerHealth(playerid, health);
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
