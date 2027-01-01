#define SSI_TESTS
#define SSI_TEST_EXIT

#include <open.mp>
#include <SSI\cooldown>
#include <SSI\test>
#include <SSI\hooks>

static
    Cooldown:Heal<8>,
    Cooldown:Repair<Vehicle:8>
;

static
    gTick
;

hook native GetTickCount() {
    return gTick;
}

test RefusedUntilItEnds() {
    gTick = 1000;
    ASSERT_EQ(Cooldown_Left(Heal, 3), 0);
    ASSERT(Cooldown_Start(Heal, 3, 500));
    ASSERT_EQ(Cooldown_Left(Heal, 3), 500);
    ASSERT_FALSE(Cooldown_Start(Heal, 3, 500));
    ASSERT(Cooldown_Start(Heal, 4, 500));

    gTick = 1499;
    ASSERT_EQ(Cooldown_Left(Heal, 3), 1);
    ASSERT_FALSE(Cooldown_Start(Heal, 3, 500));

    gTick = 1500;
    ASSERT_EQ(Cooldown_Left(Heal, 3), 0);
    ASSERT(Cooldown_Start(Heal, 3, 500));
}

test TheTimeItStartedWith() {
    gTick = 5000;
    ASSERT(Cooldown_Start(Heal, 1, 60000));

    gTick = 6000;
    ASSERT_FALSE(Cooldown_Start(Heal, 1, 500));
    ASSERT_EQ(Cooldown_Left(Heal, 1), 59000);
}

test Resets() {
    gTick = 90000;
    ASSERT(Cooldown_Start(Heal, 2, 500));
    Cooldown_Reset(Heal, 2);
    ASSERT_EQ(Cooldown_Left(Heal, 2), 0);
    ASSERT(Cooldown_Start(Heal, 2, 500));
}

test TheCountWraps() {
    gTick = cellmax - 100;
    ASSERT(Cooldown_Start(Heal, 5, 500));

    gTick = cellmin + 50;
    ASSERT_EQ(Cooldown_Left(Heal, 5), 349);
    ASSERT_FALSE(Cooldown_Start(Heal, 5, 500));

    gTick = cellmin + 399;
    ASSERT(Cooldown_Start(Heal, 5, 500));
}

test NeverStartedBelowZero() {
    gTick = -1;
    ASSERT_EQ(Cooldown_Left(Heal, 6), 0);
    ASSERT(Cooldown_Start(Heal, 6, 500));

    gTick = cellmin;
    ASSERT(Cooldown_Start(Heal, 7, 500));
}

test LeftForLong() {
    gTick = 1000;
    ASSERT(Cooldown_Start(Heal, 0, 500));

    gTick = cellmin + 2000;
    ASSERT_EQ(Cooldown_Left(Heal, 0), 0);
    ASSERT(Cooldown_Start(Heal, 0, 500));
}

test OutOfRange() {
    gTick = 1000;
    ASSERT_FALSE(Cooldown_Start(Heal, -1, 500));
    ASSERT_FALSE(Cooldown_Start(Heal, 8, 500));
    ASSERT_EQ(Cooldown_Left(Heal, 8), 0);
    Cooldown_Reset(Heal, 8);
    Cooldown_Reset(Heal, -1);
}

test OtherTags() {
    new const
        Vehicle:vehicleid = Vehicle:2
    ;

    gTick = 1000;
    ASSERT(Cooldown_Start(Repair, vehicleid, 500));
    ASSERT_EQ(Cooldown_Left(Repair, vehicleid), 500);
    Cooldown_Reset(Repair, vehicleid);
    ASSERT_EQ(Cooldown_Left(Repair, vehicleid), 0);
}

main() {
}
