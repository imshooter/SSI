#define SSI_TESTS
#define SSI_TEST_EXIT

#define SSI_DIALOG_PAGES (DialogPage:2)

#include <open.mp>
#include <SSI_Extra\async-dialog>
#include <SSI\test>
#include <SSI\hooks>

main() {
}

static
    gBot = INVALID_PLAYER_ID,
    gAnswers,
    gResponse,
    gRow,
    gText[64]
;

Answer(response, listitem) {
    CallLocalFunction("OnDialogResponse", "iiiis", gBot, SSI_DIALOG_ID, response, listitem, "x");
}

Body(output[], size = sizeof (output)) {
    new
        DIALOG_STYLE:style,
        title[64],
        button1[32],
        button2[32]
    ;

    GetPlayerDialogData(gBot, style, title, sizeof (title), output, size, button1, sizeof (button1), button2, sizeof (button2));
}

AskRow(DIALOG_STYLE:style, const header[], count, rows) {
    static
        body[1024]
    ;

    new
        answer[E_ASYNC_DIALOG]
    ;

    strcopy(body, header);

    for (new i; i != count; ++i) {
        format(body, sizeof (body), "%s%sRow %i", body, (i == 0) ? ("") : ("\n"), i);
    }

    await_arr(answer) Dialog_ShowPageAsync(gBot, style, "Rows", body, "Pick", "Close", rows);

    gAnswers += 1;
    gResponse = answer[E_ASYNC_DIALOG_RESPONSE];
    gRow      = answer[E_ASYNC_DIALOG_LISTITEM];
    strcopy(gText, answer[E_ASYNC_DIALOG_INPUTTEXT]);
}

test Pages() {
    new
        body[1024]
    ;

    gBot = NPC_Create("PageBot");
    ASSERT(IsPlayerConnected(gBot));

    AskRow(DIALOG_STYLE_LIST, "", 25, 10);
    ASSERT(Dialog_IsWaiting(gBot));
    Body(body);
    ASSERT_EQ(strfind(body, "Row 0\nRow 1\n"), 0);
    ASSERT(strfind(body, "Row 9\n>>>") != -1);
    ASSERT_EQ(strfind(body, "<<<"), -1);

    Answer(1, 10);
    ASSERT_EQ(gAnswers, 0);
    Body(body);
    ASSERT_EQ(strfind(body, "Row 10\n"), 0);
    ASSERT(strfind(body, "Row 19\n>>>\n<<<") != -1);

    Answer(1, 10);
    Body(body);
    ASSERT_EQ(strfind(body, "Row 20\n"), 0);
    ASSERT(strfind(body, "Row 24\n<<<") != -1);
    ASSERT_EQ(strfind(body, ">>>"), -1);

    Answer(1, 5);
    Body(body);
    ASSERT_EQ(strfind(body, "Row 10\n"), 0);

    Answer(1, 99);
    ASSERT_EQ(gAnswers, 0);

    Answer(1, 3);
    ASSERT_EQ(gAnswers, 1);
    ASSERT_EQ(gResponse, 1);
    ASSERT_EQ(gRow, 13);
    ASSERT_SAME(gText, "x");
    ASSERT_FALSE(Dialog_IsWaiting(gBot));

    AskRow(DIALOG_STYLE_LIST, "", 25, 10);
    Answer(0, 2);
    ASSERT_EQ(gAnswers, 2);
    ASSERT_EQ(gResponse, 0);
    ASSERT_EQ(gRow, -1);
}

test Headers() {
    new
        body[1024]
    ;

    AskRow(DIALOG_STYLE_TABLIST_HEADERS, "Name\tValue\n", 4, 3);
    Body(body);
    ASSERT_EQ(strfind(body, "Name\tValue\nRow 0\nRow 1\nRow 2\n>>>"), 0);

    Answer(1, 3);
    Body(body);
    ASSERT_EQ(strfind(body, "Name\tValue\nRow 3\n<<<"), 0);

    Answer(1, 0);
    ASSERT_EQ(gAnswers, 3);
    ASSERT_EQ(gRow, 3);
}

test EmptyPageShowsNothingOld() {
    new
        body[256]
    ;

    AskRow(DIALOG_STYLE_LIST, "", 10, 10);
    AskRow(DIALOG_STYLE_LIST, "", 0, 10);
    Body(body);
    ASSERT_SAME(body, "\n");

    AskRow(DIALOG_STYLE_TABLIST_HEADERS, "Name\tValue\n", 0, 3);
    Body(body);
    ASSERT_SAME(body, "Name\tValue\n");
    Dialog_Cancel(gBot);
}

test OnePageHasNoRowsToTurn() {
    new
        body[256]
    ;

    AskRow(DIALOG_STYLE_LIST, "", 10, 10);
    Body(body);
    ASSERT_EQ(strfind(body, ">>>"), -1);
    ASSERT_EQ(strfind(body, "<<<"), -1);

    Answer(1, 2);
    ASSERT_EQ(gAnswers, 4);
    ASSERT_EQ(gRow, 2);
}

test RefusedGoesOnAtOnce() {
    AskRow(DIALOG_STYLE_INPUT, "", 3, 10);
    ASSERT_EQ(gAnswers, 5);
    ASSERT_EQ(gResponse, 0);
    ASSERT_EQ(gRow, -1);

    AskRow(DIALOG_STYLE_LIST, "", 3, 0);
    ASSERT_EQ(gAnswers, 6);
    ASSERT_FALSE(Dialog_IsWaiting(gBot));
}

test PlainDialogTakesThePlace() {
    AskRow(DIALOG_STYLE_LIST, "", 25, 10);

    new const
        AsyncTask:asyncTask = Dialog_ShowListAsync(gBot, "Plain", "a\nb\nc", "Pick")
    ;

    AsyncTask_Keep(asyncTask);
    Answer(1, 10);
    ASSERT_EQ(gAnswers, 6);

    new
        answer[E_ASYNC_DIALOG]
    ;

    AsyncTask_GetResultArray(asyncTask, answer);
    ASSERT_EQ(answer[E_ASYNC_DIALOG_LISTITEM], 10);
    AsyncTask_Delete(asyncTask);
}

test PagesAreGivenBack() {
    for (new i; i != 10; ++i) {
        AskRow(DIALOG_STYLE_LIST, "", 25, 10);
        ASSERT(Dialog_IsWaiting(gBot));
    }

    ASSERT(Dialog_Cancel(gBot));

    for (new i; i != 10; ++i) {
        AskRow(DIALOG_STYLE_LIST, "", 25, 10);
        ASSERT(Dialog_IsWaiting(gBot));
        CallLocalFunction("OnPlayerDisconnect", "ii", gBot, 0);
    }

    ASSERT_EQ(gAnswers, 6);
    ASSERT_EQ(AsyncTask_Waiting(), 0);
}

test ValuesInTheRows() {
    new
        body[64]
    ;

    Dialog_ShowPageAsync(gBot, DIALOG_STYLE_LIST, "Rows", "%s\n%i", "Pick", "", 1, "first", 2);
    Body(body);
    ASSERT_SAME(body, "first\n>>>\n");
    ASSERT(Dialog_Cancel(gBot));
    NPC_Destroy(gBot);
}
