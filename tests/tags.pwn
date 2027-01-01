#define SSI_TESTS
#define SSI_TEST_EXIT
#define CUSTOM_TAG_TYPES House

#include <open.mp>
#include <SSI\async>
#include <SSI\group>
#include <SSI\test>
#include <SSI\hooks>

main() {
}

stock Count(SSI_TAGS:...) {
    return numargs();
}

stock Keep(SSI_TAGS:value) {
    return value;
}

test EveryTagIsTaken() {
    new const
        House:houseid = House:7,
        Group:group = Group:8,
        DynamicObject:objectid = DynamicObject:9,
        Text:textid = Text:10
    ;

    ASSERT_EQ(Count(houseid, group, objectid, textid, 1.5, true, 3), 7);
    ASSERT_EQ(Keep(houseid) + Keep(group) + Keep(objectid) + Keep(textid), 34);
    ASSERT_EQ(Keep(1.5), _:1.5);
    ASSERT_EQ(houseid, House:7);
    ASSERT_EQ(group, Group:8);
}

test TaskKeepsTaggedValues() {
    new const
        AsyncTask:asyncTask = AsyncTask_New()
    ;

    new
        House:houses[2] = { House:3, House:4 },
        House:kept[2]
    ;

    ASSERT(AsyncTask_SetResultArray(asyncTask, houses));
    ASSERT_EQ(AsyncTask_GetResultArray(asyncTask, kept), 2);
    ASSERT_EQ(kept[0], House:3);
    ASSERT_EQ(kept[1], House:4);
    AsyncTask_Delete(asyncTask);
}
