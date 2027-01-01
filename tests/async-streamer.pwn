#define SSI_TESTS
#define SSI_TEST_EXIT
#define STREAMER_ENABLE_TAGS

#include <open.mp>
#include <SSI\hooks>
#include <streamer>
#include <SSI\async>
#include <SSI\test>

/**
 * Streamer items as owners of async tasks: one destroyed, every item of a type
 * destroyed at once, and a player with the same number left alone.
 */

test OneItemGoes() {
    new const
        STREAMER_TAG_OBJECT:objectid = CreateDynamicObject(1337, 0.0, 0.0, 3.0, 0.0, 0.0, 0.0),
        AsyncTask:byObject = AsyncTask_Own(objectid, AsyncTask_New()),
        AsyncTask:byPlayer = AsyncTask_Own(_:objectid, AsyncTask_New())
    ;

    DestroyDynamicObject(objectid);
    ASSERT_FALSE(AsyncTask_IsValid(byObject));
    ASSERT(AsyncTask_IsValid(byPlayer));
    AsyncTask_Delete(byPlayer);
    ASSERT_EQ(AsyncTask_Count(), 0);
}

test EveryItemOfATypeGoes() {
    new const
        STREAMER_TAG_PICKUP:first = CreateDynamicPickup(1239, 1, 0.0, 0.0, 3.0),
        STREAMER_TAG_PICKUP:second = CreateDynamicPickup(1239, 1, 5.0, 0.0, 3.0),
        STREAMER_TAG_ACTOR:actorid = CreateDynamicActor(0, 0.0, 0.0, 3.0, 0.0),
        AsyncTask:a = AsyncTask_Own(first, AsyncTask_New()),
        AsyncTask:b = AsyncTask_Own(second, AsyncTask_New()),
        AsyncTask:c = AsyncTask_Own(actorid, AsyncTask_New())
    ;

    DestroyAllDynamicPickups();
    ASSERT_FALSE(AsyncTask_IsValid(a));
    ASSERT_FALSE(AsyncTask_IsValid(b));
    ASSERT(AsyncTask_IsValid(c));
    Streamer_DestroyAllItems(STREAMER_TYPE_ACTOR);
    ASSERT_FALSE(AsyncTask_IsValid(c));
    ASSERT_EQ(AsyncTask_Count(), 0);
}

main() {
}
