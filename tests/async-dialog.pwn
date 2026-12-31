#define SSI_TESTS
#define SSI_TEST_EXIT

#include <open.mp>
#include <SSI\async>
#include <SSI_Extra\async-dialog>
#include <SSI\test>
#include <SSI\hooks>

static
    gBot = INVALID_PLAYER_ID
;

Answer(playerid, response, listitem, const text[]) {
    CallLocalFunction("OnDialogResponse", "iiiis", playerid, SSI_DIALOG_ASYNC_ID, response, listitem, text);
}

AskName(playerid) {
    new
        answer[E_ASYNC_DIALOG]
    ;

    await_arr(answer) Dialog_ShowAsync(playerid, DIALOG_STYLE_INPUT, "Name", "Your %s name:", "Save", "Cancel", "new");

    if (!answer[E_ASYNC_DIALOG_RESPONSE]) {
        Test_Log(0);
        Test_Log(answer[E_ASYNC_DIALOG_LISTITEM]);

        return;
    }

    Test_Log(1);
    Test_Log(answer[E_ASYNC_DIALOG_LISTITEM]);
    ASSERT_SAME(answer[E_ASYNC_DIALOG_INPUTTEXT], "Tommy");
}

AskFirst(playerid) {
    await Dialog_ShowAsync(playerid, DIALOG_STYLE_MSGBOX, "First", "first", "OK");
    Test_Log(100);
}

AskSecond(playerid) {
    Test_Log(200 + await Dialog_ShowAsync(playerid, DIALOG_STYLE_MSGBOX, "Second", "second", "OK"));
}

AskAmount(playerid) {
    new
        answer[E_ASYNC_DIALOG]
    ;

    if (!await_arr(answer)<playerid> Dialog_ShowInputAsync(playerid, "Amount", "Your balance is $%i.", "Send", "Back", 42)) {
        Test_Log(0);

        return;
    }

    Test_Log(strval(answer[E_ASYNC_DIALOG_INPUTTEXT]));
}

AskList(playerid) {
    new
        answer[E_ASYNC_DIALOG]
    ;

    if (await_arr(answer) Dialog_ShowListAsync(playerid, "Pick", "a\nb\nc", "Pick")) {
        Test_Log(10 + answer[E_ASYNC_DIALOG_LISTITEM]);
        ASSERT_SAME(answer[E_ASYNC_DIALOG_INPUTTEXT], "c");
    }
}

test BotConnects() {
    Test_Async(5000);
    NPC_Create("DialogBot");
}

hook OnPlayerConnect(playerid) {
    if (IsPlayerNPC(playerid)) {
        gBot = playerid;
        Test_Done();
    }

    return 1;
}

test AnswerIsAwaited() {
    AskName(gBot);
    ASSERT_EQ(Promise_Waiting(), 1);
    Answer(gBot, 1, 3, "Tommy");
    ASSERT_LOG({1, 3});
    ASSERT_EQ(Promise_Waiting(), 0);
}

test CancelGivesZero() {
    AskName(gBot);
    Answer(gBot, 0, -1, "");
    ASSERT_LOG({0, -1});
}

test NewDialogTakesThePlace() {
    AskFirst(gBot);
    AskSecond(gBot);
    ASSERT_EQ(Promise_Waiting(), 1);
    Answer(gBot, 1, 0, "");
    ASSERT_LOG({201});
}

test StyleHelpersAndWaiting() {
    AskAmount(gBot);
    ASSERT(Dialog_IsWaiting(gBot));
    Answer(gBot, 1, 0, "75");
    ASSERT_LOG({75});
    ASSERT_FALSE(Dialog_IsWaiting(gBot));
    AskList(gBot);
    Answer(gBot, 1, 2, "c");
    ASSERT_LOG({12});
    ASSERT_EQ(Promise_Waiting(), 0);
}

test CancelDropsTheFunction() {
    AskAmount(gBot);
    ASSERT_EQ(Promise_Waiting(), 1);
    ASSERT(Dialog_Cancel(gBot));
    ASSERT_FALSE(Dialog_IsWaiting(gBot));
    ASSERT_EQ(Promise_Waiting(), 0);
    ASSERT_FALSE(Dialog_Cancel(gBot));
    Answer(gBot, 1, 0, "5");
    ASSERT_EQ(Promise_Waiting(), 0);
}

test NotConnectedGoesOnAtOnce() {
    AskName(MAX_PLAYERS - 1);
    ASSERT_LOG({0, -1});
    ASSERT_EQ(Promise_Waiting(), 0);
}

test LeavingDropsTheFunction() {
    AskName(gBot);
    ASSERT_EQ(Promise_Waiting(), 1);
    CallLocalFunction("OnPlayerDisconnect", "ii", gBot, 0);
    ASSERT_EQ(Promise_Waiting(), 0);
    ASSERT_EQ(Promise_Count(), 0);
}

main() {
}
