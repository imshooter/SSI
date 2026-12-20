#define SSI_TESTS
#define SSI_TEST_EXIT

#include <open.mp>
#include <SSI\extra>
#include <SSI\test>
#include <SSI\hooks>

new
    Extra:ThingExtra<16, 8>
;

static
    ThingExtra:gFuelColumn,
    ThingExtra:gPlateColumn,
    ThingExtra:gSeatsColumn
;

hook OnExtraInit() {
    gFuelColumn  = Extra_Column(ThingExtra, "fuel", EXTRA_FLOAT, 50.0);
    gPlateColumn = Extra_Column(ThingExtra, "plate", EXTRA_STRING, 8);
    gSeatsColumn = Extra_Column(ThingExtra, "seats", EXTRA_INT, 4);

    return 0;
}

test ExtraColumns() {
    ASSERT_EQ(_:gFuelColumn, 0);
    ASSERT_EQ(_:gPlateColumn, 1);
    ASSERT_EQ(_:gSeatsColumn, 4);
    ASSERT_EQ(_:Extra_Column(ThingExtra, "seats", EXTRA_INT, 0), 4);
    ASSERT_EQ(_:Extra_Column(ThingExtra, "plate", EXTRA_STRING, 8), 1);
    ASSERT_EQ(_:Extra_Column(ThingExtra, "plate", EXTRA_INT, 0), -1);
    ASSERT_EQ(_:Extra_Column(ThingExtra, "a", EXTRA_INT, 1), 5);
    ASSERT_EQ(_:Extra_Column(ThingExtra, "b", EXTRA_INT, 2), 6);
    ASSERT_EQ(_:Extra_Column(ThingExtra, "c", EXTRA_INT, 3), 7);
    ASSERT_EQ(_:Extra_Column(ThingExtra, "d", EXTRA_INT, 4), -1);
    ASSERT_EQ(_:Extra_Column(ThingExtra, "c", EXTRA_INT, 0), 7);
    ASSERT_EQ(Extra_Get(ThingExtra, 3, gSeatsColumn), 4);
}

main() {
}
