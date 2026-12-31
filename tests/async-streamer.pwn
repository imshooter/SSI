#define SSI_TESTS
#define SSI_TEST_EXIT
#define STREAMER_ENABLE_TAGS

#include <open.mp>
#include <SSI\hooks>
#include <streamer>
#include <SSI\async>
#include <SSI\test>

/**
 * Streamer items as owners of promises: one destroyed, every item of a type
 * destroyed at once, and a player with the same number left alone.
 */

test OneItemGoes() {
    new const
        STREAMER_TAG_OBJECT:objectid = CreateDynamicObject(1337, 0.0, 0.0, 3.0, 0.0, 0.0, 0.0),
        Promise:byObject = Promise_Own(objectid, Promise_New()),
        Promise:byPlayer = Promise_Own(_:objectid, Promise_New())
    ;

    DestroyDynamicObject(objectid);
    ASSERT_FALSE(Promise_IsValid(byObject));
    ASSERT(Promise_IsValid(byPlayer));
    Promise_Delete(byPlayer);
    ASSERT_EQ(Promise_Count(), 0);
}

test EveryItemOfATypeGoes() {
    new const
        STREAMER_TAG_PICKUP:first = CreateDynamicPickup(1239, 1, 0.0, 0.0, 3.0),
        STREAMER_TAG_PICKUP:second = CreateDynamicPickup(1239, 1, 5.0, 0.0, 3.0),
        STREAMER_TAG_ACTOR:actorid = CreateDynamicActor(0, 0.0, 0.0, 3.0, 0.0),
        Promise:a = Promise_Own(first, Promise_New()),
        Promise:b = Promise_Own(second, Promise_New()),
        Promise:c = Promise_Own(actorid, Promise_New())
    ;

    DestroyAllDynamicPickups();
    ASSERT_FALSE(Promise_IsValid(a));
    ASSERT_FALSE(Promise_IsValid(b));
    ASSERT(Promise_IsValid(c));
    Streamer_DestroyAllItems(STREAMER_TYPE_ACTOR);
    ASSERT_FALSE(Promise_IsValid(c));
    ASSERT_EQ(Promise_Count(), 0);
}

main() {
}
