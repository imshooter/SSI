#define SSI_TESTS
#define SSI_TEST_EXIT
#define STREAMER_ENABLE_TAGS

#include <open.mp>
#include <SSI\hooks>
#include <streamer>
#include <SSI\inline>
#include <SSI\test>

/**
 * Streamer items as owners of inlines: one destroyed, every item of a type
 * destroyed at once, and a player with the same number left alone.
 */

test OneItemGoes() {
    new const
        STREAMER_TAG_AREA:areaid = CreateDynamicCircle(0.0, 0.0, 5.0)
    ;

    inline Never() {
    }

    new const
        Inline:byArea   = EBC(areaid, using inline Never),
        Inline:byPlayer = EBC(_:areaid, using inline Never)
    ;

    ASSERT(Inline_IsValid(byArea));
    DestroyDynamicArea(areaid);
    ASSERT_FALSE(Inline_IsValid(byArea));
    ASSERT(Inline_IsValid(byPlayer));
    Inline_Free(byPlayer);
}

test EveryItemOfATypeGoes() {
    new const
        STREAMER_TAG_PICKUP:first  = CreateDynamicPickup(1239, 1, 0.0, 0.0, 3.0),
        STREAMER_TAG_PICKUP:second = CreateDynamicPickup(1239, 1, 5.0, 0.0, 3.0),
        STREAMER_TAG_ACTOR:actorid = CreateDynamicActor(0, 0.0, 0.0, 3.0, 0.0)
    ;

    inline Never() {
    }

    new const
        Inline:byFirst  = EBC(first, using inline Never),
        Inline:bySecond = EBC(second, using inline Never),
        Inline:byActor  = EBC(actorid, using inline Never)
    ;

    DestroyAllDynamicPickups();
    ASSERT_FALSE(Inline_IsValid(byFirst));
    ASSERT_FALSE(Inline_IsValid(bySecond));
    ASSERT(Inline_IsValid(byActor));
    Streamer_DestroyAllItems(STREAMER_TYPE_ACTOR);
    ASSERT_FALSE(Inline_IsValid(byActor));
}

main() {
}
