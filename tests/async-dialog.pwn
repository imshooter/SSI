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
    CallLocalFunction("OnDialogResponse", "iiiis", playerid, SSI_DIALOG_ID, response, listitem, text);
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
    ASSERT_EQ(AsyncTask_Waiting(), 1);
    Answer(gBot, 1, 3, "Tommy");
    ASSERT_LOG({1, 3});
    ASSERT_EQ(AsyncTask_Waiting(), 0);
}

test CancelGivesZero() {
    AskName(gBot);
    Answer(gBot, 0, -1, "");
    ASSERT_LOG({0, -1});
}

test NewDialogTakesThePlace() {
    AskFirst(gBot);
    AskSecond(gBot);
    ASSERT_EQ(AsyncTask_Waiting(), 1);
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
    ASSERT_EQ(AsyncTask_Waiting(), 0);
}

test CancelDropsTheFunction() {
    AskAmount(gBot);
    ASSERT_EQ(AsyncTask_Waiting(), 1);
    ASSERT(Dialog_Cancel(gBot));
    ASSERT_FALSE(Dialog_IsWaiting(gBot));
    ASSERT_EQ(AsyncTask_Waiting(), 0);
    ASSERT_FALSE(Dialog_Cancel(gBot));
    Answer(gBot, 1, 0, "5");
    ASSERT_EQ(AsyncTask_Waiting(), 0);
}

Check(DIALOG_STYLE:want, const wanted[]) {
    new
        DIALOG_STYLE:style,
        title[32],
        body[64],
        button1[16],
        button2[16]
    ;

    ASSERT(GetPlayerDialogData(gBot, style, title, sizeof (title), body, sizeof (body), button1, sizeof (button1), button2, sizeof (button2)));
    ASSERT_EQ(_:style, _:want);
    ASSERT_SAME(title, "Title");
    ASSERT_SAME(body, wanted);
    ASSERT_SAME(button1, "Yes");
    ASSERT_SAME(button2, "No");
    ASSERT_EQ(GetPlayerDialogID(gBot), SSI_DIALOG_ID);
    ASSERT(Dialog_IsWaiting(gBot));
}

AsyncTask:ShowStyle(DIALOG_STYLE:style, const name[]) {
    new const
        number = 7,
        Float:value = 1.5
    ;

    switch (style) {
        case DIALOG_STYLE_MSGBOX: {
            return Dialog_ShowMessageBoxAsync(gBot, "Title", "%s %i %.1f", "Yes", "No", name, number, value);
        }
        case DIALOG_STYLE_INPUT: {
            return Dialog_ShowInputAsync(gBot, "Title", "%s %i %.1f", "Yes", "No", name, number, value);
        }
        case DIALOG_STYLE_LIST: {
            return Dialog_ShowListAsync(gBot, "Title", "%s %i %.1f", "Yes", "No", name, number, value);
        }
        case DIALOG_STYLE_PASSWORD: {
            return Dialog_ShowPasswordAsync(gBot, "Title", "%s %i %.1f", "Yes", "No", name, number, value);
        }
        case DIALOG_STYLE_TABLIST: {
            return Dialog_ShowTabListAsync(gBot, "Title", "%s %i %.1f", "Yes", "No", name, number, value);
        }
        default: {
            return Dialog_ShowTabListHeadersAsync(gBot, "Title", "%s %i %.1f", "Yes", "No", name, number, value);
        }
    }
}

test EveryStyle() {
    for (new DIALOG_STYLE:style; style <= DIALOG_STYLE_TABLIST_HEADERS; ++style) {
        new
            answer[E_ASYNC_DIALOG]
        ;

        new const
            AsyncTask:asyncTask = ShowStyle(style, "ab")
        ;

        AsyncTask_Keep(asyncTask);
        Check(style, "ab 7 1.5");
        Answer(gBot, 1, _:style, "typed");
        ASSERT_FALSE(Dialog_IsWaiting(gBot));

        AsyncTask_GetResultArray(asyncTask, answer);
        ASSERT_EQ(answer[E_ASYNC_DIALOG_RESPONSE], 1);
        ASSERT_EQ(answer[E_ASYNC_DIALOG_LISTITEM], _:style);
        ASSERT_SAME(answer[E_ASYNC_DIALOG_INPUTTEXT], "typed");
        AsyncTask_Delete(asyncTask);
    }
}

test BodyWithoutValues() {
    Dialog_ShowInputAsync(gBot, "Title", "100% plain", "Yes", "No");
    Check(DIALOG_STYLE_INPUT, "100% plain");
    ASSERT(Dialog_Cancel(gBot));
}

test NotConnectedGoesOnAtOnce() {
    AskName(MAX_PLAYERS - 1);
    ASSERT_LOG({0, -1});
    ASSERT_EQ(AsyncTask_Waiting(), 0);
}

test LeavingDropsTheFunction() {
    AskName(gBot);
    ASSERT_EQ(AsyncTask_Waiting(), 1);
    CallLocalFunction("OnPlayerDisconnect", "ii", gBot, 0);
    ASSERT_EQ(AsyncTask_Waiting(), 0);
    ASSERT_EQ(AsyncTask_Count(), 0);
}

main() {
}
