#if defined _INC_SSI_SERVER
    #endinput
#endif
#define _INC_SSI_SERVER

#define SSI_TAG_TYPES AsyncTask, Bar, Command, Crate, Group, Inline, SpeedCamera, Timer, Zone, DynamicObject, DynamicPickup, DynamicCP, DynamicRaceCP, DynamicMapIcon, DynamicText3D, DynamicArea, DynamicActor

#if !defined CUSTOM_TAG_TYPES
    #define CUSTOM_TAG_TYPES SSI_TAG_TYPES
#endif

#if !defined _samp_included
    #tryinclude <open.mp>
#endif

#if !defined _samp_included
    #include <a_samp>
#endif

/**
 * The includes of the server. Every SSI library starts from this file, which
 * takes the ones the script already included, those of open.mp when there are
 * none yet, or `a_samp` where there is no `open.mp`:
 *
 *     #include <a_samp>
 *     #include <SSI\collection>
 *
 * `SSI_TAGS` are the tags that the functions of SSI take, in a value, an array
 * or a `...`, as the `GLOBAL_TAG_TYPES` of YSI. They are the tags of the
 * server, those of `SSI_TAG_TYPES` and those of `CUSTOM_TAG_TYPES`, always the
 * three together:
 *
 *     stock SendFormatted(playerid, colour, const format[], SSI_TAGS:...) {
 *     }
 *
 * `SSI_TAG_TYPES` are the tags of the ids of SSI and of the streamer. A script
 * with tags of its own writes only those, and `SSI_TAGS` has them too:
 *
 *     #define CUSTOM_TAG_TYPES House
 *
 * The functions of open.mp take `CUSTOM_TAG_TYPES` and know nothing of SSI. A
 * script with no `CUSTOM_TAG_TYPES` has `SSI_TAG_TYPES` there when this file
 * comes before `open.mp`, and a script with its own writes both:
 *
 *     #define CUSTOM_TAG_TYPES House, SSI_TAG_TYPES
 *     #include <SSI\server>
 *
 *     printf("house %i, group %i", houseid, groupid);
 *
 * The includes of SA-MP have to be the ones with `const` parameters, as
 * `pawn-lang/samp-stdlib` is. The tags `DIALOG_STYLE:`, `EDIT_RESPONSE:` and
 * `PLAYER_STATE:` stand for no tag there. SA-MP refuses a script with a public
 * of more than 31 letters, and says that its P-code file format is invalid or
 * unsupported.
 */

/**
 * # Header
 */

#if defined STRONG_TAGS
    #define SSI_TAGS {_, bool, Float, Bit, DB, DBResult, File, Menu, PlayerText, PlayerText3D, Text, Text3D, LANDING_GEAR_STATE, T_BULLET_HIT_TYPE, T_CAM_MODE, T_CARMODTYPE, T_CLICK_SOURCE, T_CONNECTION_STATUS, T_CP_TYPE, T_DIALOG_STYLE, T_DOWNLOAD_REQUEST, T_EDIT_RESPONSE, T_FIGHT_STYLE, T_FORCE_SYNC, T_HTTP_ERROR, T_HTTP_METHOD, T_KEY, T_MAPICON, T_OBJECT_MATERIAL_SIZE, T_OBJECT_MATERIAL_TEXT_ALIGN, T_PLAYER_MARKERS_MODE, T_PLAYER_RECORDING_TYPE, T_PLAYER_STATE, T_SELECT_OBJECT, T_SPECIAL_ACTION, T_SPECTATE_MODE, T_TEXT_DRAW_ALIGN, T_TEXT_DRAW_FONT, T_VARTYPE, T_VEHICLE_DOOR_STATUS, T_VEHICLE_LIGHT_STATUS, T_VEHICLE_MODEL_INFO, T_VEHICLE_PANEL_STATUS, T_VEHICLE_TYRE_STATUS, T_WEAPON, T_WEAPON_SLOT, T_WEAPONSKILL, T_WEAPONSTATE, SSI_TAG_TYPES, CUSTOM_TAG_TYPES}
#else
    #define SSI_TAGS {_, bool, Float, Bit, DB, DBResult, File, Menu, PlayerText, PlayerText3D, Text, Text3D, SSI_TAG_TYPES, CUSTOM_TAG_TYPES}
#endif

#if defined _INC_open_mp
    #define SSI@Copy strcopy
    #define SSI@Equal strequal
    #endinput
#endif

#if !defined DIALOG_STYLE
    #define DIALOG_STYLE: _:
#endif

#if !defined EDIT_RESPONSE
    #define EDIT_RESPONSE: _:
#endif

#if !defined PLAYER_STATE
    #define PLAYER_STATE: _:
#endif

/**
 * # External
 */

stock SSI@Copy(output[], const source[], size = sizeof (output)) {
    output[0] = EOS;

    return strcat(output, source, size);
}

stock bool:SSI@Equal(const left[], const right[], bool:ignorecase = false, length = cellmax) {
    if (left[0] == EOS) {
        return right[0] == EOS;
    }

    if (right[0] == EOS) {
        return false;
    }

    return strcmp(left, right, ignorecase, length) == 0;
}
