#define SSI_TESTS
#define SSI_TEST_EXIT
#define SSI_SCHEDULE_SLOTS (16)

#include <open.mp>
#include <SSI\schedule>
#include <SSI\test>

#define IDS (40)

static
    Schedule:Timer<IDS>,
    Schedule:Early<4>,
    Schedule:Plain<4>
;

static
    gSeed = 11,
    gTime[IDS],
    bool:gHas[IDS],
    bool:gSeen[IDS]
;

Rand(max) {
    gSeed = (gSeed * 1103515245 + 12345) & 0x7FFFFFFF;

    return (gSeed >>> 8) % max;
}

ModelCount() {
    new
        count
    ;

    for (new id; id != IDS; ++id) {
        if (gHas[id]) {
            ++count;
        }
    }

    return count;
}

Change(now) {
    new const
        id = Rand(IDS)
    ;

    if (Rand(4) == 0) {
        ASSERT_EQ(Schedule_Remove(Timer, id), gHas[id]);
        gHas[id] = false;

        return;
    }

    new
        at
    ;

    switch (Rand(4)) {
        case 0: {
            at = now - Rand(5);
        }
        case 1: {
            at = now + Rand(10);
        }
        case 2: {
            at = now + Rand(40);
        }
        default: {
            at = now + Rand(400);
        }
    }

    ASSERT(Schedule_Set(Timer, id, at));
    gTime[id] = at;
    gHas[id] = true;
}

Walk(now, bool:broken) {
    for (new id; id != IDS; ++id) {
        gSeen[id] = false;
    }

    new
        walked
    ;

    foreach (new id : Due(Timer, now)) {
        if (!gHas[id]) {
            printf("[schedule] %i came out without a time", id);
            ASSERT(false);
            continue;
        }

        if (gTime[id] - now > 0) {
            printf("[schedule] %i came out at %i with time %i", id, now, gTime[id]);
            ASSERT(false);
        }

        gHas[id] = false;
        gSeen[id] = true;
        ASSERT_FALSE(Schedule_Contains(Timer, id));

        if (broken && ++walked == 2) {
            break;
        }
    }

    if (broken) {
        foreach (new id : Due(Timer, now)) {
            ASSERT(gHas[id]);
            ASSERT(gTime[id] - now <= 0);
            gHas[id] = false;
        }
    }

    for (new id; id != IDS; ++id) {
        if (gHas[id] && gTime[id] - now <= 0) {
            printf("[schedule] %i with time %i was left at %i", id, gTime[id], now);
            ASSERT(false);
            gHas[id] = false;
            Schedule_Remove(Timer, id);
        }
    }

    ASSERT_EQ(Schedule_Count(Timer), ModelCount());
}

RunModel(now, rounds) {
    Schedule_Clear(Timer);

    for (new id; id != IDS; ++id) {
        gHas[id] = false;
    }

    for (new round; round != rounds; ++round) {
        for (new i = Rand(6); i != 0; --i) {
            Change(now);
        }

        switch (Rand(10)) {
            case 0: {
                now += 16 + Rand(50);
            }
            case 1: {
                now += 16;
            }
            default: {
                now += 1 + Rand(3);
            }
        }

        Walk(now, Rand(8) == 0);
    }

    for (new id; id != IDS; ++id) {
        ASSERT_EQ(Schedule_Contains(Timer, id), gHas[id]);

        if (gHas[id]) {
            ASSERT_EQ(Schedule_Time(Timer, id), gTime[id]);
        }
    }
}

test RandomAgainstModel() {
    RunModel(1000, 4000);
    RunModel(0, 1500);
    RunModel(-500000, 1500);
    RunModel(-1000, 1500);
    RunModel(cellmin + 20, 1500);
    RunModel(cellmax - 2000, 1500);
}

test FirstTimesBelowZero() {
    Schedule_Set(Early, 0, -900);
    Schedule_Set(Early, 1, -950);
    Schedule_Set(Early, 2, 30);

    new
        order[4],
        count
    ;

    foreach (new id : Due(Early, -1000)) {
        #pragma unused id

        ++count;
    }

    ASSERT_EQ(count, 0);

    foreach (new id : Due(Early, -900)) {
        order[count++] = id;
    }

    ASSERT_EQ(count, 2);
    ASSERT_EQ(order[0], 1);
    ASSERT_EQ(order[1], 0);
    ASSERT_EQ(Schedule_Count(Early), 1);

    foreach (new id : Due(Early, 30)) {
        order[count++] = id;
    }

    ASSERT_EQ(count, 3);
    ASSERT_EQ(order[2], 2);
}

test EarlierSetAfterLater() {
    Schedule_Set(Plain, 0, 1700000100);
    Schedule_Set(Plain, 1, 1700000003);

    new
        found = -1
    ;

    foreach (new id : Due(Plain, 1700000005)) {
        ASSERT_EQ(found, -1);
        found = id;
    }

    ASSERT_EQ(found, 1);
    ASSERT_EQ(Schedule_Time(Plain, 0), 1700000100);
}

test ClearInsideAWalk() {
    Schedule_Clear(Timer);
    Schedule_Set(Timer, 1, 500);
    Schedule_Set(Timer, 2, 500);

    new
        count
    ;

    foreach (new id : Due(Timer, 600)) {
        #pragma unused id

        if (++count == 1) {
            Schedule_Clear(Timer);
            Schedule_Set(Timer, 7, 590);
            Schedule_Set(Timer, 8, 700);
        }
    }

    ASSERT_EQ(count, 2);
    ASSERT_EQ(Schedule_Count(Timer), 1);
    ASSERT(Schedule_Contains(Timer, 8));
}

test SetInsideAWalk() {
    Schedule_Clear(Timer);

    for (new id; id != IDS; ++id) {
        gHas[id] = false;
    }

    new const
        now = 900000
    ;

    Schedule_Set(Timer, 1, now - 1);
    Schedule_Set(Timer, 2, now);

    new
        count,
        bool:again
    ;

    foreach (new id : Due(Timer, now)) {
        ++count;

        if (id == 1 && !again) {
            again = true;
            Schedule_Set(Timer, 3, now);
            Schedule_Set(Timer, 1, now);
        }
    }

    ASSERT_EQ(count, 4);
    ASSERT_EQ(Schedule_Count(Timer), 0);
}

main() {
}
