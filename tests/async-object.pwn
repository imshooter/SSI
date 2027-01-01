#define SSI_TESTS
#define SSI_TEST_EXIT
#define STREAMER_ENABLE_TAGS

#include <open.mp>
#include <streamer>
#include <SSI_Extra\async-object>
#include <SSI\test>
#include <SSI\hooks>

static
    gBot = INVALID_PLAYER_ID,
    gAnswer,
    gEdit[E_ASYNC_OBJECT_EDIT],
    gSelect[E_ASYNC_OBJECT_SELECT]
;

STREAMER_TAG_OBJECT:Gate() {
    return CreateDynamicObject(980, 0.0, 0.0, 3.0, 0.0, 0.0, 0.0);
}

Go(STREAMER_TAG_OBJECT:objectid, Float:x, Float:speed) {
    gAnswer = -1;
    gAnswer = await DynamicObject_MoveAsync(objectid, x, 0.0, 3.0, speed);
}

Edit(playerid, STREAMER_TAG_OBJECT:objectid) {
    new
        edit[E_ASYNC_OBJECT_EDIT]
    ;

    gAnswer = -1;
    gAnswer = await_arr(edit) DynamicObject_EditAsync(playerid, objectid);
    gEdit = edit;
}

Select(playerid) {
    new
        picked[E_ASYNC_OBJECT_SELECT]
    ;

    gAnswer = -1;
    gAnswer = await_arr(picked) DynamicObject_SelectAsync(playerid);
    gSelect = picked;
}

Answer(playerid, STREAMER_TAG_OBJECT:objectid, EDIT_RESPONSE:response, Float:x) {
    CallLocalFunction("OnPlayerEditDynamicObject", "iiiffffff", playerid, _:objectid, _:response, x, 2.0, 3.0, 4.0, 5.0, 6.0);
}

test MoveArrives() {
    new const
        STREAMER_TAG_OBJECT:gate = Gate()
    ;

    new
        Float:x,
        Float:y,
        Float:z
    ;

    Test_Async(3000);

    new const
        arrived = await DynamicObject_MoveAsync(gate, 5.0, 0.0, 3.0, 50.0)
    ;

    ASSERT_EQ(arrived, 1);
    GetDynamicObjectPos(gate, x, y, z);
    ASSERT_NEAR(x, 5.0, 0.01);
    DestroyDynamicObject(gate);
    Test_Done();
}

test MoveToTheSamePlaceArrives() {
    new const
        STREAMER_TAG_OBJECT:gate = Gate()
    ;

    Test_Async(3000);

    new const
        arrived = await DynamicObject_MoveAsync(gate, 0.0, 0.0, 3.0, 50.0)
    ;

    ASSERT_EQ(arrived, 1);
    DestroyDynamicObject(gate);
    Test_Done();
}

test MoveRefused() {
    new const
        STREAMER_TAG_OBJECT:gate = Gate()
    ;

    Go(gate, 5.0, 0.0);
    ASSERT_EQ(gAnswer, 0);
    Go(STREAMER_TAG_OBJECT:99999, 5.0, 1.0);
    ASSERT_EQ(gAnswer, 0);

    Go(gate, 5.0, 1.0);
    ASSERT_EQ(AsyncTask_Waiting(), 1);
    MoveDynamicObject(gate, 9.0, 0.0, 3.0, 0.0);
    ASSERT_EQ(AsyncTask_Waiting(), 1);
    DestroyDynamicObject(gate);
    ASSERT_EQ(AsyncTask_Waiting(), 0);
}

test MoveForgotten() {
    new const
        STREAMER_TAG_OBJECT:gate = Gate()
    ;

    Go(gate, 5.0, 1.0);
    ASSERT_EQ(AsyncTask_Waiting(), 1);
    StopDynamicObject(gate);
    ASSERT_EQ(AsyncTask_Waiting(), 0);
    ASSERT_EQ(gAnswer, -1);

    Go(gate, 5.0, 1.0);
    MoveDynamicObject(gate, 9.0, 0.0, 3.0, 1.0);
    ASSERT_EQ(AsyncTask_Waiting(), 0);
    ASSERT_EQ(gAnswer, -1);

    Go(gate, 5.0, 1.0);
    Go(gate, 6.0, 1.0);
    ASSERT_EQ(AsyncTask_Waiting(), 1);
    DestroyDynamicObject(gate);
    ASSERT_EQ(AsyncTask_Waiting(), 0);
    ASSERT_EQ(gAnswer, -1);
}

test Edits() {
    new const
        STREAMER_TAG_OBJECT:gate = Gate(),
        STREAMER_TAG_OBJECT:other = Gate()
    ;

    Edit(gBot, gate);
    ASSERT_EQ(AsyncTask_Waiting(), 1);
    Answer(gBot, gate, EDIT_RESPONSE_UPDATE, 1.0);
    Answer(gBot, other, EDIT_RESPONSE_FINAL, 1.0);
    ASSERT_EQ(gAnswer, -1);
    Answer(gBot, gate, EDIT_RESPONSE_FINAL, 1.5);
    ASSERT_EQ(gAnswer, _:EDIT_RESPONSE_FINAL);
    ASSERT_NEAR(gEdit[E_ASYNC_OBJECT_EDIT_X], 1.5, 0.001);
    ASSERT_NEAR(gEdit[E_ASYNC_OBJECT_EDIT_Z], 3.0, 0.001);
    ASSERT_NEAR(gEdit[E_ASYNC_OBJECT_EDIT_RZ], 6.0, 0.001);

    Edit(gBot, gate);
    Answer(gBot, gate, EDIT_RESPONSE_CANCEL, 1.0);
    ASSERT_EQ(gAnswer, _:EDIT_RESPONSE_CANCEL);
    ASSERT_EQ(AsyncTask_Waiting(), 0);

    DestroyDynamicObject(gate);
    DestroyDynamicObject(other);
}

test EditRefused() {
    Edit(gBot, STREAMER_TAG_OBJECT:99999);
    ASSERT_EQ(gAnswer, _:EDIT_RESPONSE_CANCEL);
    Edit(MAX_PLAYERS - 1, STREAMER_TAG_OBJECT:99999);
    ASSERT_EQ(gAnswer, _:EDIT_RESPONSE_CANCEL);
    ASSERT_EQ(AsyncTask_Waiting(), 0);
}

test EditForgotten() {
    new const
        STREAMER_TAG_OBJECT:gate = Gate(),
        STREAMER_TAG_OBJECT:other = Gate()
    ;

    Edit(gBot, gate);
    Edit(gBot, other);
    ASSERT_EQ(AsyncTask_Waiting(), 1);
    DestroyDynamicObject(gate);
    ASSERT_EQ(AsyncTask_Waiting(), 1);
    DestroyDynamicObject(other);
    ASSERT_EQ(AsyncTask_Waiting(), 0);
    ASSERT_EQ(gAnswer, -1);
}

test Selects() {
    new const
        STREAMER_TAG_OBJECT:gate = Gate()
    ;

    Select(gBot);
    CallLocalFunction("OnPlayerSelectDynamicObject", "iiifff", gBot, _:gate, 980, 1.0, 2.0, 3.5);
    ASSERT_EQ(gAnswer, _:gate);
    ASSERT_EQ(_:gSelect[E_ASYNC_OBJECT_SELECT_ID], _:gate);
    ASSERT_EQ(gSelect[E_ASYNC_OBJECT_SELECT_MODEL], 980);
    ASSERT_NEAR(gSelect[E_ASYNC_OBJECT_SELECT_Z], 3.5, 0.001);

    Select(MAX_PLAYERS - 1);
    ASSERT_EQ(gAnswer, 0);
    ASSERT_EQ(AsyncTask_Waiting(), 0);

    DestroyDynamicObject(gate);
}

test OneThingAtATime() {
    new const
        STREAMER_TAG_OBJECT:gate = Gate()
    ;

    Edit(gBot, gate);
    Select(gBot);
    ASSERT_EQ(AsyncTask_Waiting(), 1);
    Answer(gBot, gate, EDIT_RESPONSE_FINAL, 1.0);
    ASSERT_EQ(gAnswer, -1);

    CallLocalFunction("OnPlayerDisconnect", "ii", gBot, 0);
    ASSERT_EQ(AsyncTask_Waiting(), 0);
    ASSERT_EQ(gAnswer, -1);

    DestroyDynamicObject(gate);
}

hook OnGameModeInit() {
    gBot = NPC_Create("Editor");

    return 1;
}

main() {
}
