#if defined _INC_SSI_EXTRA_ASYNC_OBJECT
    #endinput
#endif
#define _INC_SSI_EXTRA_ASYNC_OBJECT

#include <SSI\server>
#include <streamer>
#include <SSI\async>
#include <SSI\iterator>
#include <SSI\hooks>

/**
 * Dynamic objects waited for with `await`: until one arrives, until a player
 * finishes editing one, or until a player selects one:
 *
 *     #include <SSI_Extra\async-object>
 *
 *     OpenGate(playerid, STREAMER_TAG_OBJECT:gate) {
 *         new const
 *             arrived = await DynamicObject_MoveAsync(gate, 10.0, 0.0, 3.0, 2.0)
 *         ;
 *
 *         if (!arrived) {
 *             return;
 *         }
 *
 *         SendClientMessage(playerid, -1, "The gate is open.");
 *     }
 *
 *     Place(playerid, STREAMER_TAG_OBJECT:objectid) {
 *         new
 *             edit[E_ASYNC_OBJECT_EDIT]
 *         ;
 *
 *         await_arr(edit) DynamicObject_EditAsync(playerid, objectid);
 *
 *         if (edit[E_ASYNC_OBJECT_EDIT_RESPONSE] != EDIT_RESPONSE_FINAL) {
 *             return;
 *         }
 *
 *         SetDynamicObjectPos(objectid, edit[E_ASYNC_OBJECT_EDIT_X], edit[E_ASYNC_OBJECT_EDIT_Y], edit[E_ASYNC_OBJECT_EDIT_Z]);
 *         SetDynamicObjectRot(objectid, edit[E_ASYNC_OBJECT_EDIT_RX], edit[E_ASYNC_OBJECT_EDIT_RY], edit[E_ASYNC_OBJECT_EDIT_RZ]);
 *     }
 *
 * - A move gives `1` when the object reaches the place it was sent to. When it
 *   is stopped, moved somewhere else or destroyed before that, the async task
 *   is deleted and the function never goes on.
 * - An edit gives its last answer, saved or cancelled. What happens in between
 *   comes in `OnPlayerEditDynamicObject`, as always.
 * - A selection gives the object, its model and where it was hit.
 * - A player edits or selects one thing at a time: a new edit or selection
 *   deletes the async task of the old one, and so does leaving.
 * - A move keeps its async task in the object's own streamer data, under a key
 *   of its own, so `E_STREAMER_EXTRA_ID` stays free.
 * - `Streamer_DestroyAllItems` does not delete the async tasks of the objects:
 *   destroy them one by one, or wait with an owner, as `await<playerid>`.
 */

/**
 * # Header
 */

enum _:E_ASYNC_OBJECT_EDIT {
    EDIT_RESPONSE:E_ASYNC_OBJECT_EDIT_RESPONSE,
    Float:E_ASYNC_OBJECT_EDIT_X,
    Float:E_ASYNC_OBJECT_EDIT_Y,
    Float:E_ASYNC_OBJECT_EDIT_Z,
    Float:E_ASYNC_OBJECT_EDIT_RX,
    Float:E_ASYNC_OBJECT_EDIT_RY,
    Float:E_ASYNC_OBJECT_EDIT_RZ
};

enum _:E_ASYNC_OBJECT_SELECT {
    STREAMER_TAG_OBJECT:E_ASYNC_OBJECT_SELECT_ID,
    E_ASYNC_OBJECT_SELECT_MODEL,
    Float:E_ASYNC_OBJECT_SELECT_X,
    Float:E_ASYNC_OBJECT_SELECT_Y,
    Float:E_ASYNC_OBJECT_SELECT_Z
};

#define SSI_ASYNC_OBJECT_NONE (STREAMER_TAG_OBJECT:0)

static enum {
    SSI_ASYNC_OBJECT_MOVE = E_STREAMER_CUSTOM(0x53534906)
};

static stock
    AsyncTask:SSI@objectAsyncTask[MAX_PLAYERS] = { INVALID_ASYNC_TASK, ... },
    STREAMER_TAG_OBJECT:SSI@objectEdited[MAX_PLAYERS],
    SSI@objectEditing
;

/**
 * # Functions
 */

/**
 * @brief      Move an object, and give the async task of its arrival.
 *
 * @param      objectid  The object.
 * @param      x         Where to, on the x axis.
 * @param      y         Where to, on the y axis.
 * @param      z         Where to, on the z axis.
 * @param      speed     The speed.
 * @param      rx        The rotation on the x axis, `-1000.0` to keep it.
 * @param      ry        The rotation on the y axis, `-1000.0` to keep it.
 * @param      rz        The rotation on the z axis, `-1000.0` to keep it.
 *
 * @return     - the async task, made once, that gets `1` when the object
 *               arrives, `0` at once when it does not exist, is attached or
 *               `speed` is `0.0`
 *             - `INVALID_ASYNC_TASK` when `MAX_ASYNC_TASKS` exist
 */
forward AsyncTask:DynamicObject_MoveAsync(STREAMER_TAG_OBJECT:objectid, Float:x, Float:y, Float:z, Float:speed, Float:rx = -1000.0, Float:ry = -1000.0, Float:rz = -1000.0);

/**
 * @brief      Let a player edit an object, and give the async task of the last
 *             answer.
 *
 * @param      playerid  The player.
 * @param      objectid  The object.
 *
 * @return     - the async task, made once, that gets an `E_ASYNC_OBJECT_EDIT`
 *               as its array, `EDIT_RESPONSE_CANCEL` at once when the player is
 *               not connected or the object does not exist
 *             - `INVALID_ASYNC_TASK` when `MAX_ASYNC_TASKS` exist
 */
forward AsyncTask:DynamicObject_EditAsync(playerid, STREAMER_TAG_OBJECT:objectid);

/**
 * @brief      Let a player select an object, and give the async task of it.
 *
 * @param      playerid  The player.
 *
 * @return     - the async task, made once, that gets an `E_ASYNC_OBJECT_SELECT`
 *               as its array, the object `0` at once when the player is not
 *               connected
 *             - `INVALID_ASYNC_TASK` when `MAX_ASYNC_TASKS` exist
 */
forward AsyncTask:DynamicObject_SelectAsync(playerid);

/**
 * # Internal
 */

native SSI@ObjectSelecting(playerid) = SelectObject;

static stock AsyncTask:SSI_ObjectMoveTakeInternal(STREAMER_TAG_OBJECT:objectid) {
    if (!Streamer_HasIntData(STREAMER_TYPE_OBJECT, objectid, SSI_ASYNC_OBJECT_MOVE)) {
        return INVALID_ASYNC_TASK;
    }

    new const
        AsyncTask:asyncTask = AsyncTask:Streamer_GetIntData(STREAMER_TYPE_OBJECT, objectid, SSI_ASYNC_OBJECT_MOVE)
    ;

    Streamer_RemoveIntData(STREAMER_TYPE_OBJECT, objectid, SSI_ASYNC_OBJECT_MOVE);

    return asyncTask;
}

static stock AsyncTask:SSI_ObjectPlayerTakeInternal(playerid) {
    new const
        AsyncTask:asyncTask = SSI@objectAsyncTask[playerid]
    ;

    if (SSI@objectEdited[playerid] != SSI_ASYNC_OBJECT_NONE) {
        SSI@objectEdited[playerid] = SSI_ASYNC_OBJECT_NONE;
        --SSI@objectEditing;
    }

    SSI@objectAsyncTask[playerid] = INVALID_ASYNC_TASK;

    return asyncTask;
}

/**
 * # External
 */

stock AsyncTask:DynamicObject_MoveAsync(STREAMER_TAG_OBJECT:objectid, Float:x, Float:y, Float:z, Float:speed, Float:rx = -1000.0, Float:ry = -1000.0, Float:rz = -1000.0) {
    new const
        AsyncTask:asyncTask = AsyncTask_New(true)
    ;

    if (asyncTask == INVALID_ASYNC_TASK) {
        return INVALID_ASYNC_TASK;
    }

    MoveDynamicObject(objectid, x, y, z, speed, rx, ry, rz);

    if (speed == 0.0) {
        AsyncTask_SetResult(asyncTask, 0);

        return asyncTask;
    }

    if (!IsDynamicObjectMoving(objectid)) {
        AsyncTask_SetResult(asyncTask, 0);

        return asyncTask;
    }

    Streamer_SetIntData(STREAMER_TYPE_OBJECT, objectid, SSI_ASYNC_OBJECT_MOVE, _:asyncTask);

    return asyncTask;
}

stock AsyncTask:DynamicObject_EditAsync(playerid, STREAMER_TAG_OBJECT:objectid) {
    new const
        AsyncTask:asyncTask = AsyncTask_New(true)
    ;

    if (asyncTask == INVALID_ASYNC_TASK) {
        return INVALID_ASYNC_TASK;
    }

    if (!IsPlayerConnected(playerid)) {
        AsyncTask_SetResult(asyncTask, _:EDIT_RESPONSE_CANCEL);

        return asyncTask;
    }

    if (!EditDynamicObject(playerid, objectid)) {
        AsyncTask_SetResult(asyncTask, _:EDIT_RESPONSE_CANCEL);

        return asyncTask;
    }

    AsyncTask_Delete(SSI_ObjectPlayerTakeInternal(playerid));

    SSI@objectAsyncTask[playerid] = asyncTask;
    SSI@objectEdited[playerid]    = objectid;
    ++SSI@objectEditing;

    return asyncTask;
}

stock AsyncTask:DynamicObject_SelectAsync(playerid) {
    new const
        AsyncTask:asyncTask = AsyncTask_New(true)
    ;

    if (asyncTask == INVALID_ASYNC_TASK) {
        return INVALID_ASYNC_TASK;
    }

    if (!SSI@ObjectSelecting(playerid)) {
        AsyncTask_SetResult(asyncTask, 0);

        return asyncTask;
    }

    AsyncTask_Delete(SSI_ObjectPlayerTakeInternal(playerid));
    SSI@objectAsyncTask[playerid] = asyncTask;

    return asyncTask;
}

/**
 * # Calls
 */

hook OnDynamicObjectMoved(STREAMER_TAG_OBJECT:objectid) {
    AsyncTask_SetResult(SSI_ObjectMoveTakeInternal(objectid), 1);

    return 1;
}

hook OnPlayerEditDynamicObject(playerid, STREAMER_TAG_OBJECT:objectid, response, Float:x, Float:y, Float:z, Float:rx, Float:ry, Float:rz) {
    if (EDIT_RESPONSE:response == EDIT_RESPONSE_UPDATE) {
        return 1;
    }

    if (SSI@objectEdited[playerid] != objectid) {
        return 1;
    }

    new const
        AsyncTask:asyncTask = SSI_ObjectPlayerTakeInternal(playerid)
    ;

    new
        answer[E_ASYNC_OBJECT_EDIT]
    ;

    answer[E_ASYNC_OBJECT_EDIT_RESPONSE] = EDIT_RESPONSE:response;
    answer[E_ASYNC_OBJECT_EDIT_X]        = x;
    answer[E_ASYNC_OBJECT_EDIT_Y]        = y;
    answer[E_ASYNC_OBJECT_EDIT_Z]        = z;
    answer[E_ASYNC_OBJECT_EDIT_RX]       = rx;
    answer[E_ASYNC_OBJECT_EDIT_RY]       = ry;
    answer[E_ASYNC_OBJECT_EDIT_RZ]       = rz;

    if (!AsyncTask_SetResultArray(asyncTask, answer)) {
        AsyncTask_SetResult(asyncTask, _:EDIT_RESPONSE_CANCEL);
    }

    return 1;
}

hook OnPlayerSelectDynamicObject(playerid, STREAMER_TAG_OBJECT:objectid, modelid, Float:x, Float:y, Float:z) {
    if (SSI@objectEdited[playerid] != SSI_ASYNC_OBJECT_NONE) {
        return 1;
    }

    new const
        AsyncTask:asyncTask = SSI_ObjectPlayerTakeInternal(playerid)
    ;

    new
        answer[E_ASYNC_OBJECT_SELECT]
    ;

    answer[E_ASYNC_OBJECT_SELECT_ID]    = objectid;
    answer[E_ASYNC_OBJECT_SELECT_MODEL] = modelid;
    answer[E_ASYNC_OBJECT_SELECT_X]     = x;
    answer[E_ASYNC_OBJECT_SELECT_Y]     = y;
    answer[E_ASYNC_OBJECT_SELECT_Z]     = z;

    if (!AsyncTask_SetResultArray(asyncTask, answer)) {
        AsyncTask_SetResult(asyncTask, 0);
    }

    return 1;
}

hook OnPlayerDisconnect(playerid, reason) {
    AsyncTask_Delete(SSI_ObjectPlayerTakeInternal(playerid));

    return 1;
}

hook native MoveDynamicObject(STREAMER_TAG_OBJECT:objectid, Float:x, Float:y, Float:z, Float:speed, Float:rx, Float:ry, Float:rz) {
    if (speed != 0.0) {
        AsyncTask_Delete(SSI_ObjectMoveTakeInternal(objectid));
    }

    return MoveDynamicObject(objectid, x, y, z, speed, rx, ry, rz);
}

hook native StopDynamicObject(STREAMER_TAG_OBJECT:objectid) {
    AsyncTask_Delete(SSI_ObjectMoveTakeInternal(objectid));

    return StopDynamicObject(objectid);
}

hook native DestroyDynamicObject(STREAMER_TAG_OBJECT:objectid) {
    AsyncTask_Delete(SSI_ObjectMoveTakeInternal(objectid));

    if (SSI@objectEditing != 0) {
        foreach (new i : Character) {
            if (SSI@objectEdited[i] == objectid) {
                AsyncTask_Delete(SSI_ObjectPlayerTakeInternal(i));
            }
        }
    }

    return DestroyDynamicObject(objectid);
}
