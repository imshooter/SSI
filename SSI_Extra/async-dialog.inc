#if defined _INC_SSI_EXTRA_ASYNC_DIALOG
    #endinput
#endif
#define _INC_SSI_EXTRA_ASYNC_DIALOG

#include <SSI\server>
#include <SSI\async>
#include <SSI\collection>
#include <SSI\va>
#include <SSI\hooks>

/**
 * Dialogs waited for with `await`, as PawnPlus's pp-dialogs:
 *
 *     #include <SSI_Extra\async-dialog>
 *
 *     AskName(playerid) {
 *         new
 *             answer[E_ASYNC_DIALOG]
 *         ;
 *
 *         await_arr(answer) Dialog_ShowInputAsync(playerid, "Name", "Your new name:", "Save", "Cancel");
 *
 *         if (!answer[E_ASYNC_DIALOG_RESPONSE]) {
 *             return;
 *         }
 *
 *         SetPlayerName(playerid, answer[E_ASYNC_DIALOG_INPUTTEXT]);
 *     }
 *
 * - The async task gets the whole answer as its array, read by `await_arr`, and
 *   the `await` gives its first cell, the response, as in PawnPlus. A dialog
 *   whose item and text do not matter is waited for with `await` alone,
 *   `response = await Dialog_ShowMessageBoxAsync(...)`.
 * - A new dialog for the same player takes the place of the one waiting: the
 *   old async task is deleted and its function never goes on. So is the
 *   function of a player who leaves, or of a dialog closed with
 *   `Dialog_Cancel`.
 * - A dialog whose answer does not matter is shown without `await`: its async
 *   task goes when it is answered.
 * - A dialog that cannot be shown gives an async task done with the response
 *   `0` and the list item `-1`, so an `await` goes on at once.
 * - `Dialog_ShowPageAsync` splits a long list into pages, with a row for the
 *   next page and one for the page before. The function goes on when a row is
 *   picked, with its place in the whole list.
 * - Every dialog shown here uses `SSI_DIALOG_ID`.
 * - On SA-MP a dialog with values has its text formatted before it is shown, up
 *   to `SSI_DIALOG_BODY` letters.
 */

/**
 * # Header
 */

#if !defined SSI_DIALOG_ID
    #define SSI_DIALOG_ID (32767)
#endif

#if !defined SSI_DIALOG_INPUT_LENGTH
    #define SSI_DIALOG_INPUT_LENGTH (128)
#endif

#if !defined SSI_DIALOG_BODY
    #define SSI_DIALOG_BODY (4096)
#endif

#if !defined SSI_DIALOG_PAGES
    #define SSI_DIALOG_PAGES (DialogPage:32)
#endif

#if !defined SSI_DIALOG_PAGE_BODY
    #define SSI_DIALOG_PAGE_BODY (4096)
#endif

#if !defined SSI_DIALOG_PAGE_TITLE
    #define SSI_DIALOG_PAGE_TITLE (64)
#endif

#if !defined SSI_DIALOG_PAGE_BUTTON
    #define SSI_DIALOG_PAGE_BUTTON (32)
#endif

#if !defined SSI_DIALOG_PAGE_ROWS
    #define SSI_DIALOG_PAGE_ROWS (10)
#endif

#if !defined SSI_DIALOG_PAGE_NEXT
    #define SSI_DIALOG_PAGE_NEXT ">>>"
#endif

#if !defined SSI_DIALOG_PAGE_BACK
    #define SSI_DIALOG_PAGE_BACK "<<<"
#endif

#define INVALID_DIALOG_PAGE (DialogPage:-1)

enum _:E_ASYNC_DIALOG {
    E_ASYNC_DIALOG_RESPONSE,
    E_ASYNC_DIALOG_LISTITEM,
    E_ASYNC_DIALOG_INPUTTEXT[SSI_DIALOG_INPUT_LENGTH]
};

#if SSI_ASYNC_ARRAY_CELLS < E_ASYNC_DIALOG
    #error SSI_ASYNC_ARRAY_CELLS is below E_ASYNC_DIALOG, so an answer does not fit an async task.
#endif

static enum E_DIALOG_PAGE_DATA {
    DIALOG_STYLE:E_DIALOG_PAGE_STYLE,
    E_DIALOG_PAGE_ROWS,
    E_DIALOG_PAGE_LISTED,
    E_DIALOG_PAGE_NUMBER,
    E_DIALOG_PAGE_HEADER,
    E_DIALOG_PAGE_START,
    E_DIALOG_PAGE_END,
    E_DIALOG_PAGE_LENGTH,
    E_DIALOG_PAGE_TITLE[SSI_DIALOG_PAGE_TITLE char],
    E_DIALOG_PAGE_BUTTON_1[SSI_DIALOG_PAGE_BUTTON char],
    E_DIALOG_PAGE_BUTTON_2[SSI_DIALOG_PAGE_BUTTON char],
    E_DIALOG_PAGE_BODY[SSI_DIALOG_PAGE_BODY char]
};

static stock
    Collection:DialogPage<SSI_DIALOG_PAGES>
;

static stock
    AsyncTask:SSI@dialogAsyncTask[MAX_PLAYERS] = { INVALID_ASYNC_TASK, ... },
    DialogPage:SSI@dialogPage[MAX_PLAYERS]     = { INVALID_DIALOG_PAGE, ... },
    SSI@dialogPageData[SSI_DIALOG_PAGES][E_DIALOG_PAGE_DATA]
;

#if !defined _INC_open_mp
    static stock
        SSI@dialogShown[MAX_PLAYERS] = { -1, ... }
    ;
#endif

/**
 * # Functions
 */

/**
 * @brief      Show a dialog and give the async task of its answer.
 *
 * @param      playerid  The player.
 * @param      style     The style of the dialog.
 * @param      title     The title.
 * @param      format    The body, formatted with the values after it.
 * @param      button1   The left button.
 * @param      button2   The right button, none when empty.
 * @param      ...       Values for `format`.
 *
 * @return     - the async task, made once, that gets the response and the
 *               answer, `0` at once when the player is not connected or the
 *               dialog was not shown
 *             - `INVALID_ASYNC_TASK` when `MAX_ASYNC_TASKS` exist
 */
forward AsyncTask:Dialog_ShowAsync(playerid, DIALOG_STYLE:style, const title[], const format[], const button1[], const button2[] = "", SSI_TAGS:...);

/**
 * @brief      `Dialog_ShowAsync` with `DIALOG_STYLE_MSGBOX`.
 */
forward AsyncTask:Dialog_ShowMessageBoxAsync(playerid, const title[], const format[], const button1[], const button2[] = "", SSI_TAGS:...);

/**
 * @brief      `Dialog_ShowAsync` with `DIALOG_STYLE_INPUT`.
 */
forward AsyncTask:Dialog_ShowInputAsync(playerid, const title[], const format[], const button1[], const button2[] = "", SSI_TAGS:...);

/**
 * @brief      `Dialog_ShowAsync` with `DIALOG_STYLE_LIST`.
 */
forward AsyncTask:Dialog_ShowListAsync(playerid, const title[], const format[], const button1[], const button2[] = "", SSI_TAGS:...);

/**
 * @brief      `Dialog_ShowAsync` with `DIALOG_STYLE_PASSWORD`.
 */
forward AsyncTask:Dialog_ShowPasswordAsync(playerid, const title[], const format[], const button1[], const button2[] = "", SSI_TAGS:...);

/**
 * @brief      `Dialog_ShowAsync` with `DIALOG_STYLE_TABLIST`.
 */
forward AsyncTask:Dialog_ShowTabListAsync(playerid, const title[], const format[], const button1[], const button2[] = "", SSI_TAGS:...);

/**
 * @brief      `Dialog_ShowAsync` with `DIALOG_STYLE_TABLIST_HEADERS`.
 */
forward AsyncTask:Dialog_ShowTabListHeadersAsync(playerid, const title[], const format[], const button1[], const button2[] = "", SSI_TAGS:...);

/**
 * @brief      Show a list split into pages and give the async task of its
 *             answer.
 *
 * `format` is formatted with the values after `rows`, one row a line. With
 * `DIALOG_STYLE_TABLIST_HEADERS` the first line is the header, shown on every
 * page. The list item of the answer is the row of the whole list, from `0`, or
 * `-1` when the dialog was cancelled.
 *
 * @param      playerid  The player.
 * @param      style     `DIALOG_STYLE_LIST`, `DIALOG_STYLE_TABLIST` or
 *                       `DIALOG_STYLE_TABLIST_HEADERS`.
 * @param      title     The title.
 * @param      format    The rows.
 * @param      button1   The left button.
 * @param      button2   The right button, none when empty.
 * @param      rows      Rows on each page.
 * @param      ...       Values for `format`.
 *
 * @return     - the async task, made once, that gets the response and the
 *               answer, `0` at once when:
 *                 + the player is not connected
 *                 + `style` is not a list, or `rows` is below `1`
 *                 + `SSI_DIALOG_PAGES` players have one open
 *                 + the dialog was not shown
 *             - `INVALID_ASYNC_TASK` when `MAX_ASYNC_TASKS` exist
 */
forward AsyncTask:Dialog_ShowPageAsync(playerid, DIALOG_STYLE:style, const title[], const format[], const button1[], const button2[] = "", rows = SSI_DIALOG_PAGE_ROWS, SSI_TAGS:...);

/**
 * @brief      Close the dialog of a player that waits for an answer. The
 *             function waiting for it never goes on.
 *
 * @param      playerid  The player.
 *
 * @return     - `true` it was closed
 *             - `false` no dialog of the player waited
 */
forward bool:Dialog_Cancel(playerid);

/**
 * @brief      Whether a dialog of a player waits for an answer.
 *
 * @param      playerid  The player.
 *
 * @return     - `true` it does
 *             - `false` it does not
 */
forward bool:Dialog_IsWaiting(playerid);

/**
 * # Internal
 */

native SSI@DialogFormat(output[], size = sizeof (output), const format[], SSI_TAGS:...) = format;

static stock SSI_DialogAnswerInternal(AsyncTask:asyncTask, response, listitem, const inputtext[]) {
    new
        answer[E_ASYNC_DIALOG]
    ;

    answer[E_ASYNC_DIALOG_RESPONSE] = response;
    answer[E_ASYNC_DIALOG_LISTITEM] = listitem;
    strcat(answer[E_ASYNC_DIALOG_INPUTTEXT], inputtext, SSI_DIALOG_INPUT_LENGTH);

    if (!AsyncTask_SetResultArray(asyncTask, answer)) {
        AsyncTask_SetResult(asyncTask, 0);
    }
}

static stock SSI_DialogForgetInternal(playerid) {
    AsyncTask_Delete(SSI@dialogAsyncTask[playerid]);
    Collection_Remove(DialogPage, SSI@dialogPage[playerid]);

    SSI@dialogAsyncTask[playerid] = INVALID_ASYNC_TASK;
    SSI@dialogPage[playerid]      = INVALID_DIALOG_PAGE;
}

static stock bool:SSI_DialogShowInternal(playerid, DIALOG_STYLE:style, const title[], const body[], const button1[], const button2[]) {
    #if defined _INC_open_mp
        return ShowPlayerDialog(playerid, SSI_DIALOG_ID, style, title, "%s", button1, button2, body);
    #else
        return ShowPlayerDialog(playerid, SSI_DIALOG_ID, style, title, body, button1, button2) != 0;
    #endif
}

static stock SSI_DialogPageCutInternal(output[], const packed[], start, end) {
    #if defined _INC_open_mp
        static
            piece[SSI_DIALOG_PAGE_BODY char]
        ;

        strmid(piece, packed, start, end);
        strunpack(output, piece, end - start + 1);
    #else
        for (new i = start; i != end; ++i) {
            output[i - start] = packed{i};
        }

        output[end - start] = EOS;
    #endif
}

static stock bool:SSI_DialogPageShowInternal(playerid, DialogPage:page) {
    static
        body[SSI_DIALOG_PAGE_BODY + 16]
    ;

    new
        title[SSI_DIALOG_PAGE_TITLE],
        button1[SSI_DIALOG_PAGE_BUTTON],
        button2[SSI_DIALOG_PAGE_BUTTON],
        listed
    ;

    new const
        header = SSI@dialogPageData[page][E_DIALOG_PAGE_HEADER],
        start  = SSI@dialogPageData[page][E_DIALOG_PAGE_START],
        length = SSI@dialogPageData[page][E_DIALOG_PAGE_LENGTH]
    ;

    new
        position = start
    ;

    for (; listed != SSI@dialogPageData[page][E_DIALOG_PAGE_ROWS] && position != length; ++listed) {
        new const
            end = strfind(SSI@dialogPageData[page][E_DIALOG_PAGE_BODY], "\n", .pos = position)
        ;

        position = (end == -1) ? length : end + 1;
    }

    new
        written = header + position - start
    ;

    SSI_DialogPageCutInternal(body, SSI@dialogPageData[page][E_DIALOG_PAGE_BODY], 0, header);
    SSI_DialogPageCutInternal(body[header], SSI@dialogPageData[page][E_DIALOG_PAGE_BODY], start, position);

    if (written == 0 || body[written - 1] != '\n') {
        body[written++] = '\n';
        body[written]   = EOS;
    }

    if (position != length) {
        strcat(body, SSI_DIALOG_PAGE_NEXT "\n");
    }

    if (SSI@dialogPageData[page][E_DIALOG_PAGE_NUMBER] > 0) {
        strcat(body, SSI_DIALOG_PAGE_BACK);
    }

    SSI@dialogPageData[page][E_DIALOG_PAGE_END]    = position;
    SSI@dialogPageData[page][E_DIALOG_PAGE_LISTED] = listed;

    strunpack(title, SSI@dialogPageData[page][E_DIALOG_PAGE_TITLE]);
    strunpack(button1, SSI@dialogPageData[page][E_DIALOG_PAGE_BUTTON_1]);
    strunpack(button2, SSI@dialogPageData[page][E_DIALOG_PAGE_BUTTON_2]);

    return SSI_DialogShowInternal(playerid, SSI@dialogPageData[page][E_DIALOG_PAGE_STYLE], title, body, button1, button2);
}

static stock SSI_DialogPageBackInternal(DialogPage:page, const body[]) {
    new
        position = SSI@dialogPageData[page][E_DIALOG_PAGE_START] - 1,
        seen
    ;

    while (position > SSI@dialogPageData[page][E_DIALOG_PAGE_HEADER]) {
        if (body{position - 1} == '\n' && ++seen == SSI@dialogPageData[page][E_DIALOG_PAGE_ROWS]) {
            break;
        }

        --position;
    }

    return position;
}

static stock bool:SSI_DialogPageTurnInternal(playerid, DialogPage:page, listitem) {
    new const
        listed = SSI@dialogPageData[page][E_DIALOG_PAGE_LISTED],
        number = SSI@dialogPageData[page][E_DIALOG_PAGE_NUMBER],
        bool:more = SSI@dialogPageData[page][E_DIALOG_PAGE_END] != SSI@dialogPageData[page][E_DIALOG_PAGE_LENGTH]
    ;

    if (0 <= listitem < listed) {
        return false;
    }

    if (more && listitem == listed) {
        SSI@dialogPageData[page][E_DIALOG_PAGE_NUMBER] = number + 1;
        SSI@dialogPageData[page][E_DIALOG_PAGE_START]  = SSI@dialogPageData[page][E_DIALOG_PAGE_END];
    } else if (number > 0 && listitem == listed + _:more) {
        SSI@dialogPageData[page][E_DIALOG_PAGE_NUMBER] = number - 1;
        SSI@dialogPageData[page][E_DIALOG_PAGE_START]  = SSI_DialogPageBackInternal(page, SSI@dialogPageData[page][E_DIALOG_PAGE_BODY]);
    }

    SSI_DialogPageShowInternal(playerid, page);

    return true;
}

/**
 * # External
 */

stock AsyncTask:Dialog_ShowAsync(playerid, DIALOG_STYLE:style, const title[], const format[], const button1[], const button2[] = "", SSI_TAGS:...) {
    new const
        AsyncTask:asyncTask = AsyncTask_New(true)
    ;

    if (asyncTask == INVALID_ASYNC_TASK) {
        return INVALID_ASYNC_TASK;
    }

    if (!IsPlayerConnected(playerid)) {
        SSI_DialogAnswerInternal(asyncTask, 0, -1, "");

        return asyncTask;
    }

    new
        bool:shown
    ;

    if (numargs() == 6) {
        shown = SSI_DialogShowInternal(playerid, style, title, format, button1, button2);
    } else {
        #if defined _INC_open_mp
            shown = ShowPlayerDialog(playerid, SSI_DIALOG_ID, style, title, format, button1, button2, ___(6));
        #else
            static
                body[SSI_DIALOG_BODY]
            ;

            SSI@DialogFormat(body, sizeof (body), format, ___(6));
            shown = SSI_DialogShowInternal(playerid, style, title, body, button1, button2);
        #endif
    }

    if (!shown) {
        SSI_DialogAnswerInternal(asyncTask, 0, -1, "");

        return asyncTask;
    }

    SSI_DialogForgetInternal(playerid);
    SSI@dialogAsyncTask[playerid] = asyncTask;

    return asyncTask;
}

stock AsyncTask:Dialog_ShowMessageBoxAsync(playerid, const title[], const format[], const button1[], const button2[] = "", SSI_TAGS:...) {
    return Dialog_ShowAsync(playerid, DIALOG_STYLE_MSGBOX, title, format, button1, button2, ___(5));
}

stock AsyncTask:Dialog_ShowInputAsync(playerid, const title[], const format[], const button1[], const button2[] = "", SSI_TAGS:...) {
    return Dialog_ShowAsync(playerid, DIALOG_STYLE_INPUT, title, format, button1, button2, ___(5));
}

stock AsyncTask:Dialog_ShowListAsync(playerid, const title[], const format[], const button1[], const button2[] = "", SSI_TAGS:...) {
    return Dialog_ShowAsync(playerid, DIALOG_STYLE_LIST, title, format, button1, button2, ___(5));
}

stock AsyncTask:Dialog_ShowPasswordAsync(playerid, const title[], const format[], const button1[], const button2[] = "", SSI_TAGS:...) {
    return Dialog_ShowAsync(playerid, DIALOG_STYLE_PASSWORD, title, format, button1, button2, ___(5));
}

stock AsyncTask:Dialog_ShowTabListAsync(playerid, const title[], const format[], const button1[], const button2[] = "", SSI_TAGS:...) {
    return Dialog_ShowAsync(playerid, DIALOG_STYLE_TABLIST, title, format, button1, button2, ___(5));
}

stock AsyncTask:Dialog_ShowTabListHeadersAsync(playerid, const title[], const format[], const button1[], const button2[] = "", SSI_TAGS:...) {
    return Dialog_ShowAsync(playerid, DIALOG_STYLE_TABLIST_HEADERS, title, format, button1, button2, ___(5));
}

stock AsyncTask:Dialog_ShowPageAsync(playerid, DIALOG_STYLE:style, const title[], const format[], const button1[], const button2[] = "", rows = SSI_DIALOG_PAGE_ROWS, SSI_TAGS:...) {
    static
        body[SSI_DIALOG_PAGE_BODY]
    ;

    new const
        AsyncTask:asyncTask = AsyncTask_New(true)
    ;

    if (asyncTask == INVALID_ASYNC_TASK) {
        return INVALID_ASYNC_TASK;
    }

    new const
        bool:list = (style == DIALOG_STYLE_LIST || style == DIALOG_STYLE_TABLIST || style == DIALOG_STYLE_TABLIST_HEADERS),
        DialogPage:page = (IsPlayerConnected(playerid) && list && rows > 0) ? Collection_Alloc(DialogPage) : INVALID_DIALOG_PAGE
    ;

    if (page == INVALID_DIALOG_PAGE) {
        SSI_DialogAnswerInternal(asyncTask, 0, -1, "");

        return asyncTask;
    }

    if (numargs() == 7) {
        SSI@Copy(body, format);
    } else {
        SSI@DialogFormat(body, sizeof (body), format, ___(7));
    }

    new const
        end = (style == DIALOG_STYLE_TABLIST_HEADERS) ? strfind(body, "\n") : 0,
        length = strlen(body),
        header = (style != DIALOG_STYLE_TABLIST_HEADERS) ? 0 : (end == -1) ? length : end + 1
    ;

    strpack(SSI@dialogPageData[page][E_DIALOG_PAGE_BODY], body, SSI_DIALOG_PAGE_BODY char);
    strpack(SSI@dialogPageData[page][E_DIALOG_PAGE_TITLE], title, SSI_DIALOG_PAGE_TITLE char);
    strpack(SSI@dialogPageData[page][E_DIALOG_PAGE_BUTTON_1], button1, SSI_DIALOG_PAGE_BUTTON char);
    strpack(SSI@dialogPageData[page][E_DIALOG_PAGE_BUTTON_2], button2, SSI_DIALOG_PAGE_BUTTON char);

    SSI@dialogPageData[page][E_DIALOG_PAGE_STYLE]  = style;
    SSI@dialogPageData[page][E_DIALOG_PAGE_ROWS]   = rows;
    SSI@dialogPageData[page][E_DIALOG_PAGE_NUMBER] = 0;
    SSI@dialogPageData[page][E_DIALOG_PAGE_HEADER] = header;
    SSI@dialogPageData[page][E_DIALOG_PAGE_START]  = header;
    SSI@dialogPageData[page][E_DIALOG_PAGE_LENGTH] = length;

    if (!SSI_DialogPageShowInternal(playerid, page)) {
        Collection_Remove(DialogPage, page);
        SSI_DialogAnswerInternal(asyncTask, 0, -1, "");

        return asyncTask;
    }

    SSI_DialogForgetInternal(playerid);
    SSI@dialogAsyncTask[playerid] = asyncTask;
    SSI@dialogPage[playerid]      = page;

    return asyncTask;
}

stock bool:Dialog_Cancel(playerid) {
    if (!Dialog_IsWaiting(playerid)) {
        return false;
    }

    SSI_DialogForgetInternal(playerid);

    #if defined _INC_open_mp
        if (GetPlayerDialogID(playerid) == SSI_DIALOG_ID) {
            HidePlayerDialog(playerid);
        }
    #else
        if (SSI@dialogShown[playerid] == SSI_DIALOG_ID) {
            ShowPlayerDialog(playerid, -1, DIALOG_STYLE_MSGBOX, " ", " ", " ", "");
        }
    #endif

    return true;
}

stock bool:Dialog_IsWaiting(playerid) {
    if (!IsPlayerConnected(playerid)) {
        return false;
    }

    return AsyncTask_IsValid(SSI@dialogAsyncTask[playerid]);
}

/**
 * # Calls
 */

#if !defined _INC_open_mp
    hook native ShowPlayerDialog(playerid, dialogid, DIALOG_STYLE:style, const title[], const body[], const button1[], const button2[]) {
        if (IsPlayerConnected(playerid)) {
            SSI@dialogShown[playerid] = dialogid;
        }

        return ShowPlayerDialog(playerid, dialogid, style, title, body, button1, button2);
    }
#endif

hook OnDialogResponse(playerid, dialogid, response, listitem, inputtext[]) {
    #if !defined _INC_open_mp
        SSI@dialogShown[playerid] = -1;
    #endif

    if (dialogid != SSI_DIALOG_ID) {
        return 1;
    }

    new const
        AsyncTask:asyncTask = SSI@dialogAsyncTask[playerid],
        DialogPage:page     = SSI@dialogPage[playerid]
    ;

    new
        row = listitem
    ;

    if (page != INVALID_DIALOG_PAGE) {
        if (response && SSI_DialogPageTurnInternal(playerid, page, listitem)) {
            return ~1;
        }

        row = response ? SSI@dialogPageData[page][E_DIALOG_PAGE_NUMBER] * SSI@dialogPageData[page][E_DIALOG_PAGE_ROWS] + listitem : -1;
        Collection_Remove(DialogPage, page);
        SSI@dialogPage[playerid] = INVALID_DIALOG_PAGE;
    }

    SSI@dialogAsyncTask[playerid] = INVALID_ASYNC_TASK;
    SSI_DialogAnswerInternal(asyncTask, response, row, inputtext);

    return ~1;
}

hook OnPlayerDisconnect(playerid, reason) {
    SSI_DialogForgetInternal(playerid);

    return 1;
}
