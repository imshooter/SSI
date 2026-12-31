#define BENCH_SIDE "PawnPlus"

#include <open.mp>
#include <PawnPlus>
#include "bench.inc"

#define HOOKS (10)

new
    gHits
;

forward @Native0(playerid, Float:health);
public @Native0(playerid, Float:health) {
    ++gHits;

    return SetPlayerHealth(playerid, health);
}

forward @Native1(playerid, Float:health);
public @Native1(playerid, Float:health) {
    ++gHits;

    return SetPlayerHealth(playerid, health);
}

forward @Native2(playerid, Float:health);
public @Native2(playerid, Float:health) {
    ++gHits;

    return SetPlayerHealth(playerid, health);
}

forward @Native3(playerid, Float:health);
public @Native3(playerid, Float:health) {
    ++gHits;

    return SetPlayerHealth(playerid, health);
}

forward @Native4(playerid, Float:health);
public @Native4(playerid, Float:health) {
    ++gHits;

    return SetPlayerHealth(playerid, health);
}

forward @Native5(playerid, Float:health);
public @Native5(playerid, Float:health) {
    ++gHits;

    return SetPlayerHealth(playerid, health);
}

forward @Native6(playerid, Float:health);
public @Native6(playerid, Float:health) {
    ++gHits;

    return SetPlayerHealth(playerid, health);
}

forward @Native7(playerid, Float:health);
public @Native7(playerid, Float:health) {
    ++gHits;

    return SetPlayerHealth(playerid, health);
}

forward @Native8(playerid, Float:health);
public @Native8(playerid, Float:health) {
    ++gHits;

    return SetPlayerHealth(playerid, health);
}

forward @Native9(playerid, Float:health);
public @Native9(playerid, Float:health) {
    ++gHits;

    return SetPlayerHealth(playerid, health);
}

Setup() {
    pp_native_hook_recursive(false);
    pawn_add_hook("SetPlayerHealth", "if", "@Native0");
    pawn_add_hook("SetPlayerHealth", "if", "@Native1");
    pawn_add_hook("SetPlayerHealth", "if", "@Native2");
    pawn_add_hook("SetPlayerHealth", "if", "@Native3");
    pawn_add_hook("SetPlayerHealth", "if", "@Native4");
    pawn_add_hook("SetPlayerHealth", "if", "@Native5");
    pawn_add_hook("SetPlayerHealth", "if", "@Native6");
    pawn_add_hook("SetPlayerHealth", "if", "@Native7");
    pawn_add_hook("SetPlayerHealth", "if", "@Native8");
    pawn_add_hook("SetPlayerHealth", "if", "@Native9");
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
