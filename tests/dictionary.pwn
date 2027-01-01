#define SSI_TESTS
#define SSI_TEST_EXIT

#include <open.mp>
#include <SSI\dictionary>
#include <SSI\test>

#define TEXT_LENGTH (12)

static
    Dictionary:SmallNumber<7>,
    Dictionary:LargeNumber<300>,
    Dictionary:SmallText<7, TEXT_LENGTH>,
    Dictionary:LargeText<300, TEXT_LENGTH>
;

static
    gSeed = 7,
    gDigest,
    gNumberPool[900],
    gTextPool[900][TEXT_LENGTH + 4]
;

static const gAlphabet[] = "abAB_9";

Rand(max) {
    gSeed = (gSeed * 1103515245 + 12345) & 0x7FFFFFFF;

    return (gSeed >>> 8) % max;
}

Fold(value) {
    gDigest = gDigest * 31 + value;
}

FillPools(size) {
    gNumberPool[0] = 0;
    gNumberPool[1] = cellmin;
    gNumberPool[2] = cellmax;
    gNumberPool[3] = -1;

    for (new i = 4; i != size; ++i) {
        gNumberPool[i] = (Rand(2) ? -1 : 1) * Rand(4096) * 65537 + Rand(3);
    }

    for (new i; i != size; ++i) {
        new const
            length = Rand(TEXT_LENGTH + 3)
        ;

        for (new j; j != length; ++j) {
            gTextPool[i][j] = gAlphabet[Rand(sizeof gAlphabet - 1)];
        }

        gTextPool[i][length] = EOS;
    }
}

SmallNumberRun(ops, pool) {
    static
        keys[7],
        values[7]
    ;

    new
        count
    ;

    Dictionary_Clear(SmallNumber);

    for (new op; op != ops; ++op) {
        new const
            key    = gNumberPool[Rand(pool)],
            action = Rand(1000)
        ;

        new
            at = -1
        ;

        for (new i; i != count; ++i) {
            if (keys[i] == key) {
                at = i;
                break;
            }
        }

        if (action < 450) {
            new const
                value    = Rand(1000000) - 500000,
                bool:set = Dictionary_Set(SmallNumber, key, value)
            ;

            Fold(_:set);

            if (at != -1) {
                ASSERT(set);
                values[at] = value;
            } else if (count == 7) {
                ASSERT_FALSE(set);
            } else {
                ASSERT(set);
                keys[count] = key;
                values[count++] = value;
            }
        } else if (action < 700) {
            new const
                bool:removed = Dictionary_Remove(SmallNumber, key)
            ;

            Fold(_:removed);
            ASSERT_EQ(removed, at != -1);

            if (at != -1) {
                keys[at] = keys[--count];
                values[at] = values[count];
            }
        } else if (action < 850) {
            new
                value = 12345
            ;

            new const
                bool:found = Dictionary_Get(SmallNumber, key, value)
            ;

            Fold(value);
            ASSERT_EQ(found, at != -1);

            if (at != -1) {
                ASSERT_EQ(value, values[at]);
            }
        } else if (action < 997) {
            ASSERT_EQ(Dictionary_Contains(SmallNumber, key), at != -1);
            ASSERT_EQ(Dictionary_Count(SmallNumber), count);
        } else {
            Dictionary_Clear(SmallNumber);
            count = 0;
            Fold(-7);
        }

        if (op % 61 != 0) {
            continue;
        }

        new
            visits
        ;

        foreach (new entry : SmallNumber) {
            new const
                walked = Dictionary_Key(SmallNumber, entry)
            ;

            new
                found = -1
            ;

            for (new i; i != count; ++i) {
                if (keys[i] == walked) {
                    found = i;
                    break;
                }
            }

            ASSERT_NE(found, -1);

            if (found != -1) {
                ASSERT_EQ(Dictionary_Value(SmallNumber, entry), values[found]);
            }

            Fold(walked);
            visits += 1;
        }

        ASSERT_EQ(visits, count);
    }
}

LargeNumberRun(ops, pool) {
    static
        keys[300],
        values[300]
    ;

    new
        count
    ;

    Dictionary_Clear(LargeNumber);

    for (new op; op != ops; ++op) {
        new const
            key    = gNumberPool[Rand(pool)],
            action = Rand(1000)
        ;

        new
            at = -1
        ;

        for (new i; i != count; ++i) {
            if (keys[i] == key) {
                at = i;
                break;
            }
        }

        if (action < 450) {
            new const
                value    = Rand(1000000) - 500000,
                bool:set = Dictionary_Set(LargeNumber, key, value)
            ;

            Fold(_:set);

            if (at != -1) {
                ASSERT(set);
                values[at] = value;
            } else if (count == 300) {
                ASSERT_FALSE(set);
            } else {
                ASSERT(set);
                keys[count] = key;
                values[count++] = value;
            }
        } else if (action < 700) {
            new const
                bool:removed = Dictionary_Remove(LargeNumber, key)
            ;

            Fold(_:removed);
            ASSERT_EQ(removed, at != -1);

            if (at != -1) {
                keys[at] = keys[--count];
                values[at] = values[count];
            }
        } else if (action < 850) {
            new
                value = 12345
            ;

            new const
                bool:found = Dictionary_Get(LargeNumber, key, value)
            ;

            Fold(value);
            ASSERT_EQ(found, at != -1);

            if (at != -1) {
                ASSERT_EQ(value, values[at]);
            }
        } else if (action < 997) {
            ASSERT_EQ(Dictionary_Contains(LargeNumber, key), at != -1);
            ASSERT_EQ(Dictionary_Count(LargeNumber), count);
        } else {
            Dictionary_Clear(LargeNumber);
            count = 0;
            Fold(-7);
        }

        if (op % 61 != 0) {
            continue;
        }

        new
            visits
        ;

        foreach (new entry : LargeNumber) {
            new const
                walked = Dictionary_Key(LargeNumber, entry)
            ;

            new
                found = -1
            ;

            for (new i; i != count; ++i) {
                if (keys[i] == walked) {
                    found = i;
                    break;
                }
            }

            ASSERT_NE(found, -1);

            if (found != -1) {
                ASSERT_EQ(Dictionary_Value(LargeNumber, entry), values[found]);
            }

            Fold(walked);
            visits += 1;
        }

        ASSERT_EQ(visits, count);
    }
}

SmallTextRun(ops, pool) {
    static
        keys[7][TEXT_LENGTH + 1],
        values[7]
    ;

    new
        count
    ;

    Dictionary_Clear(SmallText<>);

    for (new op; op != ops; ++op) {
        new const
            pick   = Rand(pool),
            action = Rand(1000)
        ;

        new
            at = -1
        ;

        if (strlen(gTextPool[pick]) <= TEXT_LENGTH) {
            for (new i; i != count; ++i) {
                if (SSI@Equal(keys[i], gTextPool[pick])) {
                    at = i;
                    break;
                }
            }
        }

        if (action < 450) {
            new const
                value    = Rand(1000000) - 500000,
                bool:set = Dictionary_Set(SmallText<>, gTextPool[pick], value)
            ;

            Fold(_:set);

            if (at != -1) {
                ASSERT(set);
                values[at] = value;
            } else if (count == 7 || strlen(gTextPool[pick]) > TEXT_LENGTH) {
                ASSERT_FALSE(set);
            } else {
                ASSERT(set);
                keys[count][0] = EOS;
                strcat(keys[count], gTextPool[pick], TEXT_LENGTH + 1);
                values[count++] = value;
            }
        } else if (action < 700) {
            new const
                bool:removed = Dictionary_Remove(SmallText<>, gTextPool[pick])
            ;

            Fold(_:removed);
            ASSERT_EQ(removed, at != -1);

            if (at != -1) {
                count -= 1;
                keys[at][0] = EOS;
                strcat(keys[at], keys[count], TEXT_LENGTH + 1);
                values[at] = values[count];
            }
        } else if (action < 850) {
            new
                value = 12345
            ;

            new const
                bool:found = Dictionary_Get(SmallText<>, gTextPool[pick], value)
            ;

            Fold(value);
            ASSERT_EQ(found, at != -1);

            if (at != -1) {
                ASSERT_EQ(value, values[at]);
            }
        } else if (action < 997) {
            ASSERT_EQ(Dictionary_Contains(SmallText<>, gTextPool[pick]), at != -1);
            ASSERT_EQ(Dictionary_Count(SmallText<>), count);
        } else {
            Dictionary_Clear(SmallText<>);
            count = 0;
            Fold(-7);
        }

        if (op % 61 != 0) {
            continue;
        }

        new
            visits,
            walked[TEXT_LENGTH + 1]
        ;

        foreach (new entry : SmallText) {
            Dictionary_Key(SmallText<>, entry, walked);

            new
                found = -1
            ;

            for (new i; i != count; ++i) {
                if (SSI@Equal(keys[i], walked)) {
                    found = i;
                    break;
                }
            }

            ASSERT_NE(found, -1);

            if (found != -1) {
                ASSERT_EQ(Dictionary_Value(SmallText<>, entry), values[found]);
            }

            Fold(strlen(walked) * 1000 + walked[0]);
            visits += 1;
        }

        ASSERT_EQ(visits, count);
    }
}

LargeTextRun(ops, pool) {
    static
        keys[300][TEXT_LENGTH + 1],
        values[300]
    ;

    new
        count
    ;

    Dictionary_Clear(LargeText<>);

    for (new op; op != ops; ++op) {
        new const
            pick   = Rand(pool),
            action = Rand(1000)
        ;

        new
            at = -1
        ;

        if (strlen(gTextPool[pick]) <= TEXT_LENGTH) {
            for (new i; i != count; ++i) {
                if (SSI@Equal(keys[i], gTextPool[pick])) {
                    at = i;
                    break;
                }
            }
        }

        if (action < 450) {
            new const
                value    = Rand(1000000) - 500000,
                bool:set = Dictionary_Set(LargeText<>, gTextPool[pick], value)
            ;

            Fold(_:set);

            if (at != -1) {
                ASSERT(set);
                values[at] = value;
            } else if (count == 300 || strlen(gTextPool[pick]) > TEXT_LENGTH) {
                ASSERT_FALSE(set);
            } else {
                ASSERT(set);
                keys[count][0] = EOS;
                strcat(keys[count], gTextPool[pick], TEXT_LENGTH + 1);
                values[count++] = value;
            }
        } else if (action < 700) {
            new const
                bool:removed = Dictionary_Remove(LargeText<>, gTextPool[pick])
            ;

            Fold(_:removed);
            ASSERT_EQ(removed, at != -1);

            if (at != -1) {
                count -= 1;
                keys[at][0] = EOS;
                strcat(keys[at], keys[count], TEXT_LENGTH + 1);
                values[at] = values[count];
            }
        } else if (action < 850) {
            new
                value = 12345
            ;

            new const
                bool:found = Dictionary_Get(LargeText<>, gTextPool[pick], value)
            ;

            Fold(value);
            ASSERT_EQ(found, at != -1);

            if (at != -1) {
                ASSERT_EQ(value, values[at]);
            }
        } else if (action < 997) {
            ASSERT_EQ(Dictionary_Contains(LargeText<>, gTextPool[pick]), at != -1);
            ASSERT_EQ(Dictionary_Count(LargeText<>), count);
        } else {
            Dictionary_Clear(LargeText<>);
            count = 0;
            Fold(-7);
        }

        if (op % 61 != 0) {
            continue;
        }

        new
            visits,
            walked[TEXT_LENGTH + 1]
        ;

        foreach (new entry : LargeText) {
            Dictionary_Key(LargeText<>, entry, walked);

            new
                found = -1
            ;

            for (new i; i != count; ++i) {
                if (SSI@Equal(keys[i], walked)) {
                    found = i;
                    break;
                }
            }

            ASSERT_NE(found, -1);

            if (found != -1) {
                ASSERT_EQ(Dictionary_Value(LargeText<>, entry), values[found]);
            }

            Fold(strlen(walked) * 1000 + walked[0]);
            visits += 1;
        }

        ASSERT_EQ(visits, count);
    }
}

test Entries() {
    new
        rows[SmallText:7],
        SmallText:entry
    ;

    Dictionary_Clear(SmallText<>);
    Dictionary_Set(SmallText<>, "gold", 1);
    Dictionary_Set(SmallText<>, "bread", 2);
    rows[Dictionary_Entry(SmallText<>, "gold")] = 700;
    rows[Dictionary_Entry(SmallText<>, "bread")] = 4;
    Dictionary_Set(SmallText<>, "milk", 3);
    Dictionary_Set(SmallText<>, "gold", 9);

    entry = Dictionary_Entry(SmallText<>, "gold");
    ASSERT_EQ(rows[entry], 700);
    ASSERT_EQ(Dictionary_Value(SmallText<>, entry), 9);

    entry = Dictionary_Entry(SmallText<>, "bread");
    ASSERT_EQ(rows[entry], 4);

    entry = Dictionary_Entry(SmallText<>, "salt");
    ASSERT_EQ(_:entry, -1);

    Dictionary_Remove(SmallText<>, "gold");
    entry = Dictionary_Entry(SmallText<>, "gold");
    ASSERT_EQ(_:entry, -1);
    Dictionary_Clear(SmallText<>);

    Dictionary_Clear(LargeNumber);

    for (new key = -140; key != 140; ++key) {
        Dictionary_Set(LargeNumber, key * 977, key);
    }

    for (new key = -140; key != 140; ++key) {
        new const
            LargeNumber:at = Dictionary_Entry(LargeNumber, key * 977)
        ;

        ASSERT_EQ(Dictionary_Key(LargeNumber, at), key * 977);
        ASSERT_EQ(Dictionary_Value(LargeNumber, at), key);
    }

    ASSERT_EQ(_:Dictionary_Entry(LargeNumber, 1), -1);
    Dictionary_Clear(LargeNumber);
}

test Numbers() {
    FillPools(sizeof gNumberPool);
    SmallNumberRun(40000, 21);
    LargeNumberRun(120000, 900);
    printf("[dictdiff] numbers %i", gDigest);
}

test Texts() {
    gDigest = 0;
    SmallTextRun(40000, 21);
    LargeTextRun(120000, 900);
    printf("[dictdiff] texts %i", gDigest);
}

main() {
}
