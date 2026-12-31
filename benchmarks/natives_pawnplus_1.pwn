#define BENCH_SIDE "PawnPlus"

#include <open.mp>
#include <PawnPlus>
#include "bench.inc"

#define HOOKS (1)

new
    gHits
;

forward @Native0(playerid, Float:health);
public @Native0(playerid, Float:health) {
    ++gHits;

    return SetPlayerHealth(playerid, health);
}

Setup() {
    pp_native_hook_recursive(false);
    pawn_add_hook("SetPlayerHealth", "if", "@Native0");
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

    Bench_End("natives", "native with 1 hooks");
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
