#if defined _INC_SSI_BENCH
    #endinput
#endif
#define _INC_SSI_BENCH

#include <SSI\amx>
#include <SSI\hooks>

/**
 * Benchmarks, the companions of `SSI\test`: functions declared with `bench`
 * that the script times when it starts. They are compiled only when
 * `SSI_BENCHES` is defined, so a script keeps them next to its code at no cost.
 *
 *     #define SSI_BENCHES
 *     #include <SSI\bench>
 *     #include <SSI\string>
 *
 *     static const gName[] = "Grove Street";
 *
 *     bench HashName() {
 *         String_Hash(gName);
 *     }
 *
 *     bench HashNameAnyCase() {
 *         String_Hash(gName, true);
 *     }
 *
 * The body is what is timed, once for each call, and no loop is written. Each
 * one is called until `SSI_BENCH_TIME` milliseconds have passed, in
 * `SSI_BENCH_ROUNDS` rounds that take turns with the others, and the fastest
 * round counts. The time of an empty body is taken away. At the end the script
 * prints the time of one call in the order they were declared, raises
 * `OnBenchesFinished` and, with `SSI_BENCH_EXIT` defined, closes the server:
 *
 *     [bench] HashName 326.9 ns
 *     [bench] HashNameAnyCase 609.2 ns
 *     [bench] DONE benches 2 in 2932 ms
 *
 * The first round waits `SSI_BENCH_DELAY` milliseconds after
 * `OnGameModeInit`, or `OnFilterScriptInit` in a filterscript, so a JIT that
 * compiles after the script loads is done. The server stops for the length of
 * one round at a time, so this is for a server with nobody in it.
 *
 * - `SSI_BENCHES` compiles and runs the benchmarks.
 * - `SSI_BENCH_ONLY` runs only the ones whose names start with it:
 *   `#define SSI_BENCH_ONLY "Hash"`.
 * - `SSI_BENCH_EXIT` closes the server when they end.
 * - Two times are compared from the same run, as the computer and what else it
 *   does change them. Less than a few percent apart is no difference.
 * - A benchmark stopped by a run time error is printed as a failure, with no
 *   time.
 */

/**
 * # Header
 */

#if !defined SSI_BENCH_MAX
    #define SSI_BENCH_MAX (128)
#endif

#if !defined SSI_BENCH_TIME
    #define SSI_BENCH_TIME (100)
#endif

#if !defined SSI_BENCH_ROUNDS
    #define SSI_BENCH_ROUNDS (5)
#endif

#if !defined SSI_BENCH_DELAY
    #define SSI_BENCH_DELAY (1000)
#endif

static stock
    SSI@benchPublic[SSI_BENCH_MAX + 1],
    SSI@benchTimes[SSI_BENCH_MAX + 1],
    Float:SSI@benchBest[SSI_BENCH_MAX + 1],
    bool:SSI@benchFailed[SSI_BENCH_MAX + 1],
    SSI@benchCount = 1,
    SSI@benchAt,
    SSI@benchRound,
    SSI@benchStart,
    SSI@benchName[64]
;

/**
 * # Functions
 */

/**
 * @brief      Declare a benchmark. Its body is one call of what is timed.
 *
 *     bench HashName() {
 *         String_Hash(gName);
 *     }
 *
 * Without `SSI_BENCHES` the benchmark is a function nothing calls, so it takes
 * no space.
 */
#if defined SSI_BENCHES
    #define bench%9\32;%0() forward @Bn_%0(SSI@times);public @Bn_%0(SSI@times){while(SSI@times--!=0)SSI@Bn_%0();return 1;}SSI@Bn_%0()
#else
    #define bench%9\32;%0() static stock SSI@Bn_%0()
#endif

#if defined SSI_BENCHES
    /**
     * # Events
     */

    /**
     * @brief      A benchmark has its time. Raised for each one at the end, in
     *             the order they were declared.
     *
     * @param      name  Its name.
     * @param      time  The time of one call, in nanoseconds.
     */
    event OnBenchFinished(const name[], Float:time);

    /**
     * @brief      The benchmarks ended.
     *
     * @param      benches  Benchmarks with a time.
     */
    event OnBenchesFinished(benches);
#endif

/**
 * # Internal
 */

native SSI@BenchTick() = GetTickCount;

#if defined SSI_BENCHES
    forward @SSI_BenchStart();
    forward @SSI_BenchNext();
    forward @SSI_BenchEmpty(times);
#endif

static stock SSI_BenchNothingInternal() {
}

static stock SSI_BenchNameInternal(index) {
    new const
        name = SSI@Amx_PublicName(index)
    ;

    new
        i
    ;

    while (i != sizeof (SSI@benchName) - 1 && (SSI@benchName[i] = SSI@Amx_ReadByte(name + i)) != EOS) {
        ++i;
    }

    SSI@benchName[i] = EOS;
}

static stock SSI_BenchFinishInternal() {
    new
        benches
    ;

    for (new slot = 1; slot != SSI@benchCount; ++slot) {
        SSI_BenchNameInternal(SSI@benchPublic[slot]);

        if (SSI@benchFailed[slot]) {
            printf("[bench] FAIL %s: stopped by a run time error", SSI@benchName[4]);

            continue;
        }

        new const
            Float:time = (SSI@benchBest[slot] > SSI@benchBest[0]) ? (SSI@benchBest[slot] - SSI@benchBest[0]) : (0.0)
        ;

        ++benches;
        printf("[bench] %s %.1f ns", SSI@benchName[4], time);

        #if defined SSI_BENCHES
            call OnBenchFinished(SSI@benchName[4], time);
        #endif
    }

    printf("[bench] DONE benches %i in %i ms", benches, SSI@BenchTick() - SSI@benchStart);

    #if defined SSI_BENCHES
        call OnBenchesFinished(benches);
    #endif

    #if defined SSI_BENCH_EXIT
        SendRconCommand("exit");
    #endif
}

/**
 * # Calls
 */

#if defined SSI_BENCHES
    public @SSI_BenchEmpty(times) {
        while (times-- != 0) {
            SSI_BenchNothingInternal();
        }

        return 1;
    }

    public @SSI_BenchStart() {
        SSI@benchStart = SSI@BenchTick();

        if (!SSI@Amx_Ready()) {
            printf("[bench] FAIL the code of the script cannot be read");
            SSI_BenchFinishInternal();

            return 1;
        }

        for (new i; i != SSI@amxPublicCount; ++i) {
            new const
                name = SSI@Amx_PublicName(i)
            ;

            if (SSI@Amx_StartsWith(name, "@SSI_BenchEmpty")) {
                SSI@benchPublic[0] = i;

                continue;
            }

            if (!SSI@Amx_StartsWith(name, "@Bn_")) {
                continue;
            }

            #if defined SSI_BENCH_ONLY
                if (!SSI@Amx_StartsWith(name + 4, SSI_BENCH_ONLY)) {
                    continue;
                }
            #endif

            if (SSI@benchCount == sizeof (SSI@benchPublic)) {
                printf("[bench] FAIL more than SSI_BENCH_MAX benchmarks, the rest did not run");

                break;
            }

            new const
                address = SSI@Amx_Read(SSI@Amx_Public(i))
            ;

            new
                k = SSI@benchCount++
            ;

            while (k != 1 && SSI@Amx_Read(SSI@Amx_Public(SSI@benchPublic[k - 1])) > address) {
                SSI@benchPublic[k] = SSI@benchPublic[--k];
            }

            SSI@benchPublic[k] = i;
        }

        SetTimer("@SSI_BenchNext", 0, false);

        return 1;
    }

    public @SSI_BenchNext() {
        new
            times = max(SSI@benchTimes[SSI@benchAt], 1),
            elapsed
        ;

        SSI_BenchNameInternal(SSI@benchPublic[SSI@benchAt]);

        while (!SSI@benchFailed[SSI@benchAt]) {
            new const
                start = SSI@BenchTick()
            ;

            SSI@benchFailed[SSI@benchAt] = !CallLocalFunction(SSI@benchName, "i", times);
            elapsed = SSI@BenchTick() - start;

            if (elapsed >= SSI_BENCH_TIME) {
                break;
            }

            if (times >= 1 << 27) {
                break;
            }

            times *= (elapsed < SSI_BENCH_TIME / 8) ? 8 : 2;
        }

        new const
            Float:time = float(elapsed) * 1000000.0 / float(times)
        ;

        if (SSI@benchTimes[SSI@benchAt] == 0 || time < SSI@benchBest[SSI@benchAt]) {
            SSI@benchBest[SSI@benchAt] = time;
        }

        SSI@benchTimes[SSI@benchAt] = times;

        if (++SSI@benchAt == SSI@benchCount) {
            SSI@benchAt = 0;
            ++SSI@benchRound;
        }

        if (SSI@benchRound == SSI_BENCH_ROUNDS) {
            SSI_BenchFinishInternal();

            return 1;
        }

        SetTimer("@SSI_BenchNext", 0, false);

        return 1;
    }

    #if defined FILTERSCRIPT
        hook OnFilterScriptInit() {
            SetTimer("@SSI_BenchStart", SSI_BENCH_DELAY, false);

            return 1;
        }
    #else
        hook OnGameModeInit() {
            SetTimer("@SSI_BenchStart", SSI_BENCH_DELAY, false);

            return 1;
        }
    #endif
#endif
