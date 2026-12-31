#define SSI_TESTS
#define SSI_TEST_EXIT
#define STREAMER_ENABLE_TAGS

#include <open.mp>
#include <SSI\hooks>
#include <streamer>
#include <SSI\async>
#include <SSI\test>

/**
 * Streamer items as owners of tasks: one destroyed, every item of a type
 * destroyed at once, and a player with the same number left alone.
 */

test OneItemGoes() {
    new const
        STREAMER_TAG_OBJECT:objectid = CreateDynamicObject(1337, 0.0, 0.0, 3.0, 0.0, 0.0, 0.0),
        Task:byObject = Task_Own(objectid, Task_New()),
        Task:byPlayer = Task_Own(_:objectid, Task_New())
    ;

    DestroyDynamicObject(objectid);
    ASSERT_FALSE(Task_IsValid(byObject));
    ASSERT(Task_IsValid(byPlayer));
    Task_Delete(byPlayer);
    ASSERT_EQ(Task_Count(), 0);
}

test EveryItemOfATypeGoes() {
    new const
        STREAMER_TAG_PICKUP:first = CreateDynamicPickup(1239, 1, 0.0, 0.0, 3.0),
        STREAMER_TAG_PICKUP:second = CreateDynamicPickup(1239, 1, 5.0, 0.0, 3.0),
        STREAMER_TAG_ACTOR:actorid = CreateDynamicActor(0, 0.0, 0.0, 3.0, 0.0),
        Task:a = Task_Own(first, Task_New()),
        Task:b = Task_Own(second, Task_New()),
        Task:c = Task_Own(actorid, Task_New())
    ;

    DestroyAllDynamicPickups();
    ASSERT_FALSE(Task_IsValid(a));
    ASSERT_FALSE(Task_IsValid(b));
    ASSERT(Task_IsValid(c));
    Streamer_DestroyAllItems(STREAMER_TYPE_ACTOR);
    ASSERT_FALSE(Task_IsValid(c));
    ASSERT_EQ(Task_Count(), 0);
}

main() {
}
