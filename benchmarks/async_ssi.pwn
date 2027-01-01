#define BENCH_SIDE "SSI"

#include <open.mp>
#include <SSI\async>
#include "bench.inc"

new
    gHits
;

forward @Wait(AsyncTask:task);
forward @WaitWide(AsyncTask:task);

public @Wait(AsyncTask:task) {
    new
        value = 3
    ;

    value += AsyncTask_Await(task);
    gBenchSink += value;
    ++gHits;

    return 1;
}

public @WaitWide(AsyncTask:task) {
    new
        a0 = 1, a1, a2, a3, a4, a5, a6, a7, a8, a9,
        b0, b1, b2, b3, b4, b5, b6, b7, b8, b9,
        c0, c1, c2, c3, c4, c5, c6, c7, c8, c9,
        d0
    ;

    d0 = AsyncTask_Await(task);
    gBenchSink += a0 + a1 + a2 + a3 + a4 + a5 + a6 + a7 + a8 + a9;
    gBenchSink += b0 + b1 + b2 + b3 + b4 + b5 + b6 + b7 + b8 + b9;
    gBenchSink += c0 + c1 + c2 + c3 + c4 + c5 + c6 + c7 + c8 + c9;
    gBenchSink += d0;
    ++gHits;

    return 1;
}

Setup() {
}

Run() {
    Bench_Begin();

    do {
        for (new i; i != BENCH_BATCH; ++i) {
            AsyncTask_Delete(AsyncTask_New());
        }
    } while (Bench_Next(BENCH_BATCH));

    Bench_End("async", "make and delete a task");

    gHits = 0;
    Bench_Begin();

    do {
        for (new i; i != BENCH_BATCH; ++i) {
            new const
                AsyncTask:task = AsyncTask_New()
            ;

            CallLocalFunction("@Wait", "i", _:task);
            AsyncTask_SetResult(task, 1);
            AsyncTask_Delete(task);
        }
    } while (Bench_Next(BENCH_BATCH));

    Bench_End("async", "wait and go on, 1 local");
    Bench_Check("waits", gHits, gBenchOps);

    gHits = 0;
    Bench_Begin();

    do {
        for (new i; i != BENCH_BATCH; ++i) {
            new const
                AsyncTask:task = AsyncTask_New()
            ;

            CallLocalFunction("@WaitWide", "i", _:task);
            AsyncTask_SetResult(task, 1);
            AsyncTask_Delete(task);
        }
    } while (Bench_Next(BENCH_BATCH));

    Bench_End("async", "wait and go on, 31 locals");
    Bench_Check("wide waits", gHits, gBenchOps);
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
