#if defined _INC_SSI_VEHICLE_OBJECTIVE
    #endinput
#endif
#define _INC_SSI_VEHICLE_OBJECTIVE

#include <open.mp>
#include <streamer>
#include <SSI\collection>
#include <SSI\iterator>
#include <SSI\task>
#include <SSI\hooks>

/**
 * Marks the vehicle a player was sent to: with the yellow arrow while it is
 * near them, and with a blip on the radar, which follows it, while it is too
 * far to be seen. There is no mark while they are in it, as driver or
 * passenger. A player is sent to one vehicle at a time, until it is destroyed.
 */

/**
 * # Header
 */

#if !defined VEHICLE_OBJECTIVE_ICON
    #define VEHICLE_OBJECTIVE_ICON (55)
#endif

#if !defined VEHICLE_OBJECTIVE_ICON_COLOUR
    #define VEHICLE_OBJECTIVE_ICON_COLOUR (0)
#endif

#if !defined VEHICLE_OBJECTIVE_ICON_STEP
    #define VEHICLE_OBJECTIVE_ICON_STEP (1000)
#endif

static
    gObjectiveVehicle[MAX_PLAYERS] = { INVALID_VEHICLE_ID, ... },
    STREAMER_TAG_MAP_ICON:gObjectiveIcon[MAX_PLAYERS],
    Collection:ObjectiveIcon<MAX_PLAYERS>
;

#define ObjectiveIcon:SSI@tag _:

/**
 * # Functions
 */

/**
 * @brief      Send a player to a vehicle.
 *
 * Replaces the vehicle they were sent to before.
 *
 * @param      playerid   Player to send.
 * @param      vehicleid  Vehicle to send them to.
 *
 * @return     - `true` they are sent to it
 *             - `false` `vehicleid` is not a vehicle or `playerid` is not
 *               connected
 */
forward bool:SetPlayerObjectiveVehicle(playerid, vehicleid);

/**
 * @brief      Stop sending a player to a vehicle.
 *
 * @param      playerid  Player to change.
 *
 * @return     - `true` the marks were removed
 *             - `false` they were not sent anywhere
 */
forward bool:ClearPlayerObjectiveVehicle(playerid);

/**
 * @brief      The vehicle a player was sent to.
 *
 * @param      playerid  Player to read.
 *
 * @return     - the vehicle
 *             - `INVALID_VEHICLE_ID` they were not sent to one
 */
forward GetPlayerObjectiveVehicle(playerid);

/**
 * @brief      Show the arrow again.
 *
 * The client loses it when the player changes virtual world, which is not
 * reported, so call this after moving one.
 *
 * @param      playerid  Player to show it to.
 *
 * @return     - `true` it is shown again
 *             - `false` they were not sent anywhere
 */
forward bool:RefreshPlayerObjectiveVehicle(playerid);

/**
 * # Internal
 */

static stock HideObjectiveIconInternal(playerid) {
    if (Collection_Remove(ObjectiveIcon, playerid)) {
        DestroyDynamicMapIcon(gObjectiveIcon[playerid]);
    }
}

static stock MarkObjectiveInternal(playerid, bool:near) {
    new const
        vehicleid   = gObjectiveVehicle[playerid],
        bool:inside = GetPlayerVehicleID(playerid) == vehicleid
    ;

    SetVehicleParamsForPlayer(vehicleid, playerid, .objective = !inside);

    if (inside || near) {
        HideObjectiveIconInternal(playerid);

        return;
    }

    if (!Collection_Add(ObjectiveIcon, playerid)) {
        return;
    }

    new
        Float:x,
        Float:y,
        Float:z
    ;

    GetVehiclePos(vehicleid, x, y, z);

    gObjectiveIcon[playerid] = CreateDynamicMapIcon(x, y, z,
        VEHICLE_OBJECTIVE_ICON, VEHICLE_OBJECTIVE_ICON_COLOUR,
        .playerid = playerid, .streamdistance = -1.0, .style = MAPICON_GLOBAL
    );
}

/**
 * # External
 */

stock bool:SetPlayerObjectiveVehicle(playerid, vehicleid) {
    if (!IsPlayerConnected(playerid)) {
        return false;
    }

    if (!IsValidVehicle(vehicleid)) {
        return false;
    }

    ClearPlayerObjectiveVehicle(playerid);

    gObjectiveVehicle[playerid] = vehicleid;

    MarkObjectiveInternal(playerid, IsVehicleStreamedIn(vehicleid, playerid));

    return true;
}

stock bool:ClearPlayerObjectiveVehicle(playerid) {
    if (GetPlayerObjectiveVehicle(playerid) == INVALID_VEHICLE_ID) {
        return false;
    }

    SetVehicleParamsForPlayer(gObjectiveVehicle[playerid], playerid, .objective = false);
    HideObjectiveIconInternal(playerid);

    gObjectiveVehicle[playerid] = INVALID_VEHICLE_ID;

    return true;
}

stock GetPlayerObjectiveVehicle(playerid) {
    return IsPlayerConnected(playerid) ? gObjectiveVehicle[playerid] : INVALID_VEHICLE_ID;
}

stock bool:RefreshPlayerObjectiveVehicle(playerid) {
    new const
        vehicleid = GetPlayerObjectiveVehicle(playerid)
    ;

    if (vehicleid == INVALID_VEHICLE_ID) {
        return false;
    }

    MarkObjectiveInternal(playerid, IsVehicleStreamedIn(vehicleid, playerid));

    return true;
}

/**
 * # Calls
 */

task ObjectiveIconStep[VEHICLE_OBJECTIVE_ICON_STEP]() {
    foreach (new playerid : ObjectiveIcon) {
        new
            Float:x,
            Float:y,
            Float:z
        ;

        Streamer_GetItemPos(STREAMER_TYPE_MAP_ICON, gObjectiveIcon[playerid], x, y, z);

        if (GetVehicleDistanceFromPoint(gObjectiveVehicle[playerid], x, y, z) > 1.0) {
            GetVehiclePos(gObjectiveVehicle[playerid], x, y, z);
            Streamer_SetItemPos(STREAMER_TYPE_MAP_ICON, gObjectiveIcon[playerid], x, y, z);
        }
    }
}

hook OnPlayerDisconnect(playerid, reason) {
    ClearPlayerObjectiveVehicle(playerid);

    return 1;
}

hook OnPlayerStateChange(playerid, PLAYER_STATE:newstate, PLAYER_STATE:oldstate) {
    RefreshPlayerObjectiveVehicle(playerid);

    return 1;
}

/**
 * The client loses the arrow with the world, which is not reported, but the
 * interior mostly changes with it.
 */
hook OnPlayerInteriorChange(playerid, newinteriorid, oldinteriorid) {
    RefreshPlayerObjectiveVehicle(playerid);

    return 1;
}

hook OnVehicleStreamIn(vehicleid, forplayerid) {
    if (gObjectiveVehicle[forplayerid] == vehicleid) {
        MarkObjectiveInternal(forplayerid, true);
    }

    return 1;
}

hook OnVehicleStreamOut(vehicleid, forplayerid) {
    if (gObjectiveVehicle[forplayerid] == vehicleid) {
        MarkObjectiveInternal(forplayerid, false);
    }

    return 1;
}

hook native bool:DestroyVehicle(vehicleid) {
    if (IsValidVehicle(vehicleid)) {
        foreach (new playerid : Character) {
            if (gObjectiveVehicle[playerid] == vehicleid) {
                ClearPlayerObjectiveVehicle(playerid);
            }
        }
    }

    return DestroyVehicle(vehicleid);
}
