#define SSI_TESTS
#define SSI_TEST_EXIT
#define SSI_BENCHES
#define SSI_BENCH_TIME (20)
#define SSI_BENCH_ROUNDS (3)
#define SSI_BENCH_DELAY (100)

#include <open.mp>
#include <SSI\bench>
#include <SSI\test>
#include <SSI\hooks>

static
    gSum,
    gFinished,
    Float:gTime[4],
    bool:gNamed[4]
;

static const gNames[][] = {
    "Nothing",
    "Zebra",
    "Loop",
    "Alpha"
};

static Count(times) {
    for (new i; i != times; ++i) {
        gSum += i;
    }
}

static Broken(index) {
    new
        small[2]
    ;

    return small[index];
}

bench Nothing() {
}

bench Zebra() {
    Count(10);
}

bench Stopped() {
    Broken(5);
}

bench Loop() {
    Count(1000);
}

bench Alpha() {
    Count(10);
}

hook OnBenchFinished(const name[], Float:time) {
    if (gFinished < sizeof (gTime)) {
        gNamed[gFinished] = strcmp(name, gNames[gFinished]) == 0;
        gTime[gFinished] = time;
    }

    ++gFinished;

    return 0;
}

hook OnBenchesFinished(benches) {
    ASSERT_EQ(benches, 4);
    ASSERT_EQ(gFinished, 4);

    for (new i; i != sizeof (gNamed); ++i) {
        ASSERT(gNamed[i]);
    }

    ASSERT_LT(gTime[0], gTime[1]);
    ASSERT_GT(gTime[1], 0.0);
    ASSERT_GT(gTime[2], gTime[1] * 20.0);
    ASSERT_LT(gTime[3], gTime[1] * 3.0);
    Test_Done();

    return 0;
}

test TimesAndOrder() {
    Test_Async(20000);
}

main() {
}
