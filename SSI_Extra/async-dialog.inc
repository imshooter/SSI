#if defined _INC_SSI_EXTRA_ASYNC_DIALOG
    #endinput
#endif
#define _INC_SSI_EXTRA_ASYNC_DIALOG

#include <open.mp>
#include <SSI\async>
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
 * - The promise gets the whole answer as its array, read by `await_arr`, and
 *   the `await` gives its first cell, the response, as in PawnPlus. A dialog
 *   whose item and text do not matter is waited for with `await` alone,
 *   `if (await Dialog_ShowMessageBoxAsync(...))`.
 * - A new dialog for the same player takes the place of the one waiting: the
 *   old promise is deleted and its function never goes on. So is the function
 *   of a player who leaves, or of a dialog closed with `Dialog_Cancel`.
 * - A dialog whose answer does not matter is shown without `await`: its promise
 *   goes when it is answered.
 * - A dialog that cannot be shown gives a promise done with the response `0`
 *   and the list item `-1`, so an `await` goes on at once.
 * - Every dialog shown here uses `SSI_DIALOG_ASYNC_ID`.
 */

/**
 * # Header
 */

#if !defined SSI_DIALOG_ASYNC_ID
    #define SSI_DIALOG_ASYNC_ID (32766)
#endif

#if !defined SSI_DIALOG_INPUT_LENGTH
    #define SSI_DIALOG_INPUT_LENGTH (128)
#endif

/**
 * The answer of a dialog, read by `await_arr`.
 */
enum _:E_ASYNC_DIALOG {
    E_ASYNC_DIALOG_RESPONSE,
    E_ASYNC_DIALOG_LISTITEM,
    E_ASYNC_DIALOG_INPUTTEXT[SSI_DIALOG_INPUT_LENGTH]
};

#if SSI_ASYNC_ARRAY_CELLS < E_ASYNC_DIALOG
    #error SSI_ASYNC_ARRAY_CELLS is below E_ASYNC_DIALOG, so an answer does not fit a promise.
#endif

static stock
    Promise:SSI@dialogPromise[MAX_PLAYERS] = { INVALID_PROMISE, ... }
;

/**
 * # Functions
 */

/**
 * @brief      Show a dialog and give the promise of its answer.
 *
 * @param      playerid  The player.
 * @param      style     The style of the dialog.
 * @param      title     The title.
 * @param      format    The body, formatted with the values after it.
 * @param      button1   The left button.
 * @param      button2   The right button, none when empty.
 * @param      ...       Values for `format`.
 *
 * @return     - the promise, made once, that gets the response and the answer,
 *               `0` at once when the player is not connected or the dialog was
 *               not shown
 *             - `INVALID_PROMISE` when `MAX_PROMISES` exist
 */
forward Promise:Dialog_ShowAsync(playerid, DIALOG_STYLE:style, const title[], const format[], const button1[], const button2[] = "", OPEN_MP_TAGS:...);

/**
 * @brief      `Dialog_ShowAsync` with `DIALOG_STYLE_MSGBOX`.
 */
forward Promise:Dialog_ShowMessageBoxAsync(playerid, const title[], const format[], const button1[], const button2[] = "", OPEN_MP_TAGS:...);

/**
 * @brief      `Dialog_ShowAsync` with `DIALOG_STYLE_INPUT`.
 */
forward Promise:Dialog_ShowInputAsync(playerid, const title[], const format[], const button1[], const button2[] = "", OPEN_MP_TAGS:...);

/**
 * @brief      `Dialog_ShowAsync` with `DIALOG_STYLE_LIST`.
 */
forward Promise:Dialog_ShowListAsync(playerid, const title[], const format[], const button1[], const button2[] = "", OPEN_MP_TAGS:...);

/**
 * @brief      `Dialog_ShowAsync` with `DIALOG_STYLE_PASSWORD`.
 */
forward Promise:Dialog_ShowPasswordAsync(playerid, const title[], const format[], const button1[], const button2[] = "", OPEN_MP_TAGS:...);

/**
 * @brief      `Dialog_ShowAsync` with `DIALOG_STYLE_TABLIST`.
 */
forward Promise:Dialog_ShowTabListAsync(playerid, const title[], const format[], const button1[], const button2[] = "", OPEN_MP_TAGS:...);

/**
 * @brief      `Dialog_ShowAsync` with `DIALOG_STYLE_TABLIST_HEADERS`.
 */
forward Promise:Dialog_ShowTabListHeadersAsync(playerid, const title[], const format[], const button1[], const button2[] = "", OPEN_MP_TAGS:...);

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

/**
 * Gives a promise the response and the whole answer. When no array is left for
 * it, the promise gets `0`, so a function never takes an item it was not given.
 */
static stock SSI_DialogAnswerInternal(Promise:promise, response, listitem, const inputtext[]) {
    new
        answer[E_ASYNC_DIALOG]
    ;

    answer[E_ASYNC_DIALOG_RESPONSE] = response;
    answer[E_ASYNC_DIALOG_LISTITEM] = listitem;
    strcat(answer[E_ASYNC_DIALOG_INPUTTEXT], inputtext, SSI_DIALOG_INPUT_LENGTH);

    if (!Promise_SetResultArray(promise, answer)) {
        Promise_SetResult(promise, 0);
    }
}

/**
 * # External
 */

stock Promise:Dialog_ShowAsync(playerid, DIALOG_STYLE:style, const title[], const format[], const button1[], const button2[] = "", OPEN_MP_TAGS:...) {
    new const
        Promise:promise = Promise_New(true)
    ;

    if (promise == INVALID_PROMISE) {
        return INVALID_PROMISE;
    }

    if (!IsPlayerConnected(playerid)) {
        SSI_DialogAnswerInternal(promise, 0, -1, "");

        return promise;
    }

    if (numargs() == 6) {
        if (!ShowPlayerDialog(playerid, SSI_DIALOG_ASYNC_ID, style, title, "%s", button1, button2, format)) {
            SSI_DialogAnswerInternal(promise, 0, -1, "");

            return promise;
        }
    } else if (!ShowPlayerDialog(playerid, SSI_DIALOG_ASYNC_ID, style, title, format, button1, button2, ___(6))) {
        SSI_DialogAnswerInternal(promise, 0, -1, "");

        return promise;
    }

    Promise_Delete(SSI@dialogPromise[playerid]);
    SSI@dialogPromise[playerid] = promise;

    return promise;
}

stock Promise:Dialog_ShowMessageBoxAsync(playerid, const title[], const format[], const button1[], const button2[] = "", OPEN_MP_TAGS:...) {
    return Dialog_ShowAsync(playerid, DIALOG_STYLE_MSGBOX, title, format, button1, button2, ___(5));
}

stock Promise:Dialog_ShowInputAsync(playerid, const title[], const format[], const button1[], const button2[] = "", OPEN_MP_TAGS:...) {
    return Dialog_ShowAsync(playerid, DIALOG_STYLE_INPUT, title, format, button1, button2, ___(5));
}

stock Promise:Dialog_ShowListAsync(playerid, const title[], const format[], const button1[], const button2[] = "", OPEN_MP_TAGS:...) {
    return Dialog_ShowAsync(playerid, DIALOG_STYLE_LIST, title, format, button1, button2, ___(5));
}

stock Promise:Dialog_ShowPasswordAsync(playerid, const title[], const format[], const button1[], const button2[] = "", OPEN_MP_TAGS:...) {
    return Dialog_ShowAsync(playerid, DIALOG_STYLE_PASSWORD, title, format, button1, button2, ___(5));
}

stock Promise:Dialog_ShowTabListAsync(playerid, const title[], const format[], const button1[], const button2[] = "", OPEN_MP_TAGS:...) {
    return Dialog_ShowAsync(playerid, DIALOG_STYLE_TABLIST, title, format, button1, button2, ___(5));
}

stock Promise:Dialog_ShowTabListHeadersAsync(playerid, const title[], const format[], const button1[], const button2[] = "", OPEN_MP_TAGS:...) {
    return Dialog_ShowAsync(playerid, DIALOG_STYLE_TABLIST_HEADERS, title, format, button1, button2, ___(5));
}

stock bool:Dialog_Cancel(playerid) {
    if (!Dialog_IsWaiting(playerid)) {
        return false;
    }

    Promise_Delete(SSI@dialogPromise[playerid]);
    SSI@dialogPromise[playerid] = INVALID_PROMISE;

    if (GetPlayerDialogID(playerid) == SSI_DIALOG_ASYNC_ID) {
        HidePlayerDialog(playerid);
    }

    return true;
}

stock bool:Dialog_IsWaiting(playerid) {
    if (!IsPlayerConnected(playerid)) {
        return false;
    }

    return Promise_IsValid(SSI@dialogPromise[playerid]);
}

/**
 * # Calls
 */

hook OnDialogResponse(playerid, dialogid, response, listitem, inputtext[]) {
    if (dialogid != SSI_DIALOG_ASYNC_ID) {
        return 1;
    }

    new const
        Promise:promise = SSI@dialogPromise[playerid]
    ;

    SSI@dialogPromise[playerid] = INVALID_PROMISE;
    SSI_DialogAnswerInternal(promise, response, listitem, inputtext);

    return ~1;
}

hook OnPlayerDisconnect(playerid, reason) {
    Promise_Delete(SSI@dialogPromise[playerid]);
    SSI@dialogPromise[playerid] = INVALID_PROMISE;

    return 1;
}
