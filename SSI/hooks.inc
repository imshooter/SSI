#include <SSI\unique>

#if defined _INC_y_hooks
    #error SSI\hooks is not compatible with y_hooks
#endif

#if defined _INC_SSI_HOOKS
    #endinput
#endif
#define _INC_SSI_HOOKS

#include <SSI\server>
#include <SSI\amx>

/**
 * Hooks, as in y_hooks: any number of functions for one callback, and hooks
 * that replace a native or a function. Every file that hooks includes this
 * last, after its other includes. Each include moves on to new names, so a file
 * hooks the same callback once, or more often with a suffix written after the
 * name of the callback: `hook OnPlayerConnect@1(playerid)`.
 *
 *     #include <SSI\hooks>
 *
 *     hook OnPlayerConnect(playerid) {
 *         SendClientMessage(playerid, -1, "Welcome.");
 *
 *         return 1;
 *     }
 *
 * The hooks of a callback run in the order they were declared, from the first
 * include to the last, and then the public of the callback, if the script has
 * one. `hook early` runs before the other hooks and `hook late` after the
 * public, each kind in the order it was declared, so a late hook also comes
 * after a library that hooks the callback with a public of its own, as ALS
 * does:
 *
 *     hook late OnPlayerConnect(playerid) {
 *         TogglePlayerSpectating(playerid, true);
 *
 *         return 1;
 *     }
 *
 * A hook is a public named `@`, a digit, the callback, its suffix and two more
 * letters, so a script has no publics of its own whose names start with `@` and
 * a digit. SA-MP refuses a script with a public of more than 31 letters, which
 * leaves 27 there for a callback and its suffix.
 *
 * The callback returns what they all returned, joined with `&` when its default
 * return is `1` and with `|` when it is `0`. A hook that returns `~0` or `~1`
 * ends the chain there: the callback returns `0` or `1` and nothing after that
 * hook runs. A hook can be written for a state, as a public can:
 * `hook OnPlayerSpawn(playerid) <round:running>`. In a state it does not name,
 * the hook does nothing.
 *
 * The callbacks of open.mp and of the streamer, Pawn.CMD, Pawn.RakNet,
 * crashdetect and sscanf return `1` by default, as in y_hooks, apart from
 * `OnPlayerCommandText` and `OnRconCommand`. Every other callback, as the events
 * a script calls with `CallLocalFunction`, returns `0` by default, so a hook
 * returning `1` makes the callback return `1`. A callback that needs another
 * default sets it with `DEFINE_HOOK_RETURN__(callback, value);`, outside any
 * function.
 *
 * `hook native` replaces a native, and `hook function` or `hook stock` a
 * function of the script. The hook declared last runs first. Inside a hook, a
 * call to the native or function it replaces calls the hook declared before
 * it, and in the first hook it calls the native or the function:
 *
 *     hook native SetPlayerHealth(playerid, Float:health) {
 *         return SetPlayerHealth(playerid, health > 100.0 ? 100.0 : health);
 *     }
 *
 * An include holds any number of these hooks. A native or function hooked
 * twice in one include takes a suffix on the second, as a callback does:
 * `hook native SetPlayerHealth@1(playerid, Float:health)`. Only the calls made
 * by this script are hooked.
 *
 * The chains are built the first time `OnGameModeInit` or `OnFilterScriptInit`
 * runs. Each chain is a few cells of code, written over a function of `nop`s
 * kept for them, which calls the hooks and the public one after another with
 * the arguments copied once, so a hook costs a call and one or two
 * instructions. The public of a callback is turned into its chain. A callback
 * with hooks and no public gets a public named after it, so the server and the
 * plugins find it as if it had been written. A public that only returns `0`,
 * as `event` writes one, in a callback whose default is `0`, is left out of its
 * chain and jumps to it, so calling it as a function runs the hooks. The hooks
 * see `-1` from `numargs`, the same as in y_hooks. Every call to a hooked
 * native or function is pointed at the hook declared last, and the call inside
 * a hook at the one declared before it, so these hooks cost a call each. When
 * the code of the script cannot be read, the script stops at start up with an
 * index out of bounds error.
 */

/**
 * # Header
 */

#if !defined SSI_HOOKS_CODE
    #define SSI_HOOKS_CODE (8192)
#endif

#if SSI_HOOKS_CODE > 16384
    #error SSI_HOOKS_CODE can be at most 16384.
#endif

#if !defined SSI_HOOKS_FUNCTIONS
    #define SSI_HOOKS_FUNCTIONS (64)
#endif

enum {
    SSI_HOOK_EARLY,
    SSI_HOOK_PLAIN,
    SSI_HOOK_LATE,
    SSI_HOOK_FUNCTION,
    SSI_HOOK_KINDS
};

static enum E_SSI_HOOK_FUNCTION {
    E_SSI_HOOK_TARGET,
    bool:E_SSI_HOOK_NATIVE,
    E_SSI_HOOK_BODY,
    E_SSI_HOOK_NEXT,
    E_SSI_HOOK_HEAD
};

static enum E_SSI_HOOK_GROUP {
    E_SSI_HOOK_FIRST,
    E_SSI_HOOK_LAST,
    bool:E_SSI_HOOK_MIXED
};

static stock
    SSI@hookBound[SSI_HOOK_KINDS + 1],
    SSI@hookGroup[SSI_HOOK_FUNCTION][E_SSI_HOOK_GROUP],
    SSI@hookAt,
    SSI@hookCapacity,
    bool:SSI@hookCounting,
    SSI@hookStart,
    SSI@hookCopy,
    SSI@hookRareAnd,
    SSI@hookRareOr,
    SSI@hookTail,
    SSI@hookNeutral[2],
    SSI@hookGameModeInit,
    SSI@hookFilterScriptInit,
    bool:SSI@hookPlain,
    SSI@hookSwitch,
    SSI@hookCasetbl,
    SSI@hookCells[160][2],
    SSI@hookCellCount,
    SSI@hookFunction[SSI_HOOKS_FUNCTIONS][E_SSI_HOOK_FUNCTION],
    SSI@hookFunctions,
    bool:SSI@hookReady
;

static stock const SSI@hookCallbacks[][] = {
    !"OnActorStreamIn",
    !"OnActorStreamOut",
    !"OnCachedInit",
    !"OnClientCheckResponse",
    !"OnDialogResponse",
    !"OnDynamicActorStreamIn",
    !"OnDynamicActorStreamOut",
    !"OnDynamicObjectMoved",
    !"OnEnterExitModShop",
    !"OnFilterScriptExit",
    !"OnFilterScriptInit",
    !"OnGameModeExit",
    !"OnGameModeInit",
    !"OnIncomingConnection",
    !"OnIncomingPacket",
    !"OnIncomingRPC",
    !"OnNPCChangeNode",
    !"OnNPCCreate",
    !"OnNPCDeath",
    !"OnNPCDestroy",
    !"OnNPCFinishMove",
    !"OnNPCFinishMovePath",
    !"OnNPCFinishMovePathPoint",
    !"OnNPCFinishNode",
    !"OnNPCFinishNodePoint",
    !"OnNPCGiveDamage",
    !"OnNPCPlaybackEnd",
    !"OnNPCPlaybackStart",
    !"OnNPCRespawn",
    !"OnNPCSpawn",
    !"OnNPCTakeDamage",
    !"OnNPCWeaponShot",
    !"OnNPCWeaponStateChange",
    !"OnObjectMoved",
    !"OnOutcomingPacket",
    !"OnOutcomingRPC",
    !"OnOutgoingPacket",
    !"OnOutgoingRPC",
    !"OnPickupStreamIn",
    !"OnPickupStreamOut",
    !"OnPlayerClickGangZone",
    !"OnPlayerClickMap",
    !"OnPlayerClickPlayer",
    !"OnPlayerClickPlayerGangZone",
    !"OnPlayerClickPlayerTextDraw",
    !"OnPlayerClickTextDraw",
    !"OnPlayerCommandPerformed",
    !"OnPlayerCommandReceived",
    !"OnPlayerConnect",
    !"OnPlayerDeath",
    !"OnPlayerDisconnect",
    !"OnPlayerEditAttachedObject",
    !"OnPlayerEditDynamicObject",
    !"OnPlayerEditObject",
    !"OnPlayerEnterCheckpoint",
    !"OnPlayerEnterDynamicArea",
    !"OnPlayerEnterDynamicCP",
    !"OnPlayerEnterDynamicRaceCP",
    !"OnPlayerEnterGangZone",
    !"OnPlayerEnterPlayerGangZone",
    !"OnPlayerEnterRaceCheckpoint",
    !"OnPlayerEnterVehicle",
    !"OnPlayerExitVehicle",
    !"OnPlayerExitedMenu",
    !"OnPlayerFinishedDownloading",
    !"OnPlayerGiveDamage",
    !"OnPlayerGiveDamageActor",
    !"OnPlayerGiveDamageDynamicActor",
    !"OnPlayerInteriorChange",
    !"OnPlayerKeyStateChange",
    !"OnPlayerLeaveCheckpoint",
    !"OnPlayerLeaveDynamicArea",
    !"OnPlayerLeaveDynamicCP",
    !"OnPlayerLeaveDynamicRaceCP",
    !"OnPlayerLeaveGangZone",
    !"OnPlayerLeavePlayerGangZone",
    !"OnPlayerLeaveRaceCheckpoint",
    !"OnPlayerObjectMoved",
    !"OnPlayerPickUpDynamicPickup",
    !"OnPlayerPickUpPickup",
    !"OnPlayerPickUpPlayerPickup",
    !"OnPlayerPickupStreamIn",
    !"OnPlayerPickupStreamOut",
    !"OnPlayerRequestClass",
    !"OnPlayerRequestDownload",
    !"OnPlayerRequestSpawn",
    !"OnPlayerSelectDynamicObject",
    !"OnPlayerSelectObject",
    !"OnPlayerSelectedMenuRow",
    !"OnPlayerShootDynamicObject",
    !"OnPlayerSpawn",
    !"OnPlayerStateChange",
    !"OnPlayerStreamIn",
    !"OnPlayerStreamOut",
    !"OnPlayerTakeDamage",
    !"OnPlayerText",
    !"OnPlayerUpdate",
    !"OnPlayerWeaponShot",
    !"OnRconLoginAttempt",
    !"OnRuntimeError",
    !"OnScriptLoadPlayer",
    !"OnScriptUnloadPlayer",
    !"OnTrailerUpdate",
    !"OnUnoccupiedVehicleUpdate",
    !"OnVehicleDamageStatusUpdate",
    !"OnVehicleDeath",
    !"OnVehicleMod",
    !"OnVehiclePaintjob",
    !"OnVehicleRespray",
    !"OnVehicleSirenStateChange",
    !"OnVehicleSpawn",
    !"OnVehicleStreamIn",
    !"OnVehicleStreamOut",
    !"Streamer_OnItemStreamIn",
    !"Streamer_OnItemStreamOut",
    !"Streamer_OnPluginError"
};

/**
 * # Functions
 */

/**
 * @brief      Declare a hook of a callback, with `early` or `late` one that
 *             runs before its other hooks or after its public, with `native`
 *             a hook of a native, or with `function` or `stock` a hook of a
 *             function of the script.
 *
 *     hook OnPlayerDisconnect(playerid, reason) {
 *         return 1;
 *     }
 */
#define hook%0(%1) forward SSI_UNIQUE<@1%0...>(%1);SSI_UNIQUE<@1%0...>(%1)

/**
 * @brief      Set the default return of a callback: `1` joins the returns of its
 *             hooks with `&`, `0` with `|`.
 *
 *     DEFINE_HOOK_RETURN__(OnPlayerReachGoal, 1);
 */
#define DEFINE_HOOK_RETURN__(%0,%1) forward @Hr_%0();@Hr_%0(){return(%1);}forward @Hr_%0()

/**
 * @brief      Declare an event: a callback the script raises itself by calling
 *             it as a function, which runs its hooks.
 *
 *     event OnPlayerReachGoal(playerid, goal);
 *
 *     ReachGoal(playerid, goal) {
 *         return call OnPlayerReachGoal(playerid, goal);
 *     }
 *
 * The event is a public that returns `0`, so it answers `0` until a hook
 * answers. Raising it costs about 1.8 us less than `CallLocalFunction`, keeps
 * the tags of its arguments, passes strings by reference and is checked by the
 * compiler. The script answers it with hooks, never with a public.
 */
#define event%0(%1) forward%0(%1);public%0(%1){return 0;}forward%0(%1)

/**
 * @brief      Raise an event declared with `event`: its hooks run, and it
 *             answers what they joined. A plain call does the same, and `call`
 *             marks the call as an event.
 *
 *     call OnPlayerReachGoal(playerid, goal);
 *
 * The event's name starts with `On`, as callbacks do.
 */
#define call%0\32;On%1(%2) On%1(%2)

#define @1%0\32; @1
#define @0%0\32; @0
#define @2%0\32; @2
#define @1early%0\32; @0
#define @1late%0\32; @2
#define @1native%0(%1);%2\32;native%3...>(%4) SSI@HT%3@:A:B:;(sysreq.c)(%4)
#define @1function%0(%1);%2\32;function%3...>(%4) SSI@HT%3@:A:B:;(call)(%4)
#define @1stock%0(%1);%2\32;stock%3...>(%4) SSI@HT%3@:A:B:;(call)(%4)
#define SSI@HT%9\32;%0:%1:%2:%3;(%4)(%5) SSI@H%2(%1)(%0)(%4)(%5)
#define SSI@HA(%0@%1)(%2)(%3)(%4) SSI@HN(%0)(%0@Hn@%1)(%2:)(%3)(%4)
#define SSI@HB(%0)(%1@%2)(%3)(%4) SSI@HN(%1)(%1@Hn@%2)()(%3)(%4)
#define SSI@HN(%0)(%1)(%2)(%3)(%4) %2SSI_UNIQUE<%1...>(%4);forward SSI_UNIQUE<@3...>();SSI_UNIQUE<@3...>()<SSI_UNIQUE<SSI@HS...>:SSI_UNIQUE<%1...>>{__emit(%3 %0,call SSI_UNIQUE<%1...>);}%2SSI_UNIQUE<%1...>(%4)

/**
 * # Internal
 */

#define SSI@NOP8 nop, nop, nop, nop, nop, nop, nop, nop
#define SSI@NOP64 SSI@NOP8, SSI@NOP8, SSI@NOP8, SSI@NOP8, SSI@NOP8, SSI@NOP8, SSI@NOP8, SSI@NOP8
#define SSI@NOP512 SSI@NOP64, SSI@NOP64, SSI@NOP64, SSI@NOP64, SSI@NOP64, SSI@NOP64, SSI@NOP64, SSI@NOP64

static stock SSI_HooksSpaceInternal() {
    __emit(SSI@NOP512);
    __emit(SSI@NOP512);
    __emit(SSI@NOP512);
    __emit(SSI@NOP512);

    #if SSI_HOOKS_CODE > 2048
        __emit(SSI@NOP512);
        __emit(SSI@NOP512);
        __emit(SSI@NOP512);
        __emit(SSI@NOP512);
    #endif

    #if SSI_HOOKS_CODE > 4096
        __emit(SSI@NOP512);
        __emit(SSI@NOP512);
        __emit(SSI@NOP512);
        __emit(SSI@NOP512);
    #endif

    #if SSI_HOOKS_CODE > 6144
        __emit(SSI@NOP512);
        __emit(SSI@NOP512);
        __emit(SSI@NOP512);
        __emit(SSI@NOP512);
    #endif

    #if SSI_HOOKS_CODE > 8192
        __emit(SSI@NOP512);
        __emit(SSI@NOP512);
        __emit(SSI@NOP512);
        __emit(SSI@NOP512);
    #endif

    #if SSI_HOOKS_CODE > 10240
        __emit(SSI@NOP512);
        __emit(SSI@NOP512);
        __emit(SSI@NOP512);
        __emit(SSI@NOP512);
    #endif

    #if SSI_HOOKS_CODE > 12288
        __emit(SSI@NOP512);
        __emit(SSI@NOP512);
        __emit(SSI@NOP512);
        __emit(SSI@NOP512);
    #endif

    #if SSI_HOOKS_CODE > 14336
        __emit(SSI@NOP512);
        __emit(SSI@NOP512);
        __emit(SSI@NOP512);
        __emit(SSI@NOP512);
    #endif
}

static stock SSI_HooksSwitchInternal(value) {
    switch (value) {
        case 0: {
            return 1;
        }
    }

    return 0;
}

static stock SSI_HooksFullInternal(needed) {
    new
        space[1]
    ;

    return space[needed];
}

static stock SSI_HooksTooManyInternal(count) {
    new
        functions[SSI_HOOKS_FUNCTIONS]
    ;

    return functions[count];
}

static stock SSI_HooksUnknownInternal(address) {
    new
        opcode[1]
    ;

    return opcode[address];
}

static stock SSI_HooksCallInternal(address) {
    if (address == 0) {
        return 1;
    }

    __emit(
        push.c 0,
        lctrl 6,
        add.c 28,
        push.pri,
        load.s.pri address,
        sctrl 6,
        retn
    );

    return 0;
}

static stock SSI_HooksPatchInternal(index, value) {
    if (SSI@hookCounting) {
        return;
    }

    SSI@Amx_Write(SSI@amxCode + SSI@hookStart + index * 4, value);
}

static stock SSI_HooksEmitInternal(value) {
    SSI_HooksPatchInternal(SSI@hookAt++, value);
}

static stock SSI_HooksOpInternal(opcode) {
    SSI_HooksPatchInternal(SSI@hookAt++, SSI@amxOpcode[opcode]);
}

static stock SSI_HooksHereInternal(index) {
    return SSI@hookStart + index * 4 + SSI@amxDelta;
}

static stock SSI_HooksByteInternal(index, offset) {
    return SSI@Amx_ReadByte(SSI@Amx_PublicName(index) + offset);
}

static stock SSI_HooksCompareInternal(left, right) {
    new const
        a = SSI@Amx_PublicName(left),
        b = SSI@Amx_PublicName(right)
    ;

    for (new i; i != 64; ++i) {
        new const
            x = SSI@Amx_ReadByte(a + i),
            y = SSI@Amx_ReadByte(b + i)
        ;

        if (x != y) {
            return x - y;
        }

        if (x == 0) {
            return 0;
        }
    }

    return 0;
}

static stock SSI_HooksMatchInternal(index, const name[]) {
    for (new i; i != 64; ++i) {
        new const
            x = SSI_HooksByteInternal(index, i)
        ;

        if (x != name[i]) {
            return name[i] - x;
        }

        if (x == 0) {
            return 0;
        }
    }

    return 0;
}

static stock SSI_HooksLowInternal(const name[]) {
    new
        low,
        high = SSI@amxPublicCount
    ;

    while (low != high) {
        new const
            middle = (low + high) >>> 1
        ;

        if (SSI_HooksMatchInternal(middle, name) > 0) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }

    return low;
}

static stock SSI_HooksFindInternal(const name[]) {
    new const
        index = SSI_HooksLowInternal(name)
    ;

    if (index == SSI@amxPublicCount) {
        return -1;
    }

    return (SSI_HooksMatchInternal(index, name) == 0) ? index : -1;
}

static stock SSI_HooksBoundsInternal() {
    new
        name[4]
    ;

    for (new kind; kind != sizeof SSI@hookBound; ++kind) {
        format(name, sizeof name, "@%i", kind);
        SSI@hookBound[kind] = SSI_HooksLowInternal(name);
    }
}

static stock bool:SSI_HooksServerInternal(const callback[]) {
    new
        low,
        high = sizeof SSI@hookCallbacks - 1
    ;

    while (low <= high) {
        new const
            middle = (low + high) >>> 1,
            order  = strcmp(callback, SSI@hookCallbacks[middle])
        ;

        if (order == 0) {
            return true;
        }

        if (order < 0) {
            high = middle - 1;
        } else {
            low = middle + 1;
        }
    }

    return false;
}

static stock SSI_HooksOpcodesInternal() {
    SSI@hookPlain = true;

    for (new i; i != sizeof SSI@amxOpcode; ++i) {
        if (SSI@amxOpcode[i] != -1 && SSI@amxOpcode[i] != i) {
            SSI@hookPlain = false;
        }
    }

    new const
        sample = SSI@Amx_Entry(__addressof(SSI_HooksSwitchInternal)) + SSI@amxCode
    ;

    if (SSI@Amx_Read(sample) != SSI@amxOpcode[SSI_OP_LOAD_S_PRI]) {
        return;
    }

    SSI@hookSwitch = SSI@Amx_Read(sample + 8);
    SSI@hookCasetbl = SSI@Amx_Read(SSI@Amx_Read(sample + 12) - SSI@amxDelta + SSI@amxCode);

    if (SSI@hookSwitch != SSI_OP_SWITCH || SSI@hookCasetbl != SSI_OP_CASETBL) {
        SSI@hookPlain = false;
    }

    if (SSI@hookPlain) {
        return;
    }

    for (new i; i != sizeof SSI@amxOpcode; ++i) {
        if (SSI@amxOpcode[i] == -1) {
            continue;
        }

        if (i == SSI_OP_SWITCH) {
            continue;
        }

        if (i == SSI_OP_CASETBL) {
            continue;
        }

        SSI@hookCells[SSI@hookCellCount][0] = SSI@amxOpcode[i];
        SSI@hookCells[SSI@hookCellCount++][1] = i;
    }

    SSI@hookCells[SSI@hookCellCount][0] = SSI@hookSwitch;
    SSI@hookCells[SSI@hookCellCount++][1] = SSI_OP_SWITCH;
    SSI@hookCells[SSI@hookCellCount][0] = SSI@hookCasetbl;
    SSI@hookCells[SSI@hookCellCount++][1] = SSI_OP_CASETBL;

    for (new i = 1; i != SSI@hookCellCount; ++i) {
        new const
            cell   = SSI@hookCells[i][0],
            opcode = SSI@hookCells[i][1]
        ;

        new
            j = i
        ;

        while (j != 0 && SSI@hookCells[j - 1][0] > cell) {
            SSI@hookCells[j][0] = SSI@hookCells[j - 1][0];
            SSI@hookCells[j][1] = SSI@hookCells[j - 1][1];
            --j;
        }

        SSI@hookCells[j][0] = cell;
        SSI@hookCells[j][1] = opcode;
    }
}

static stock SSI_HooksDecodeInternal(cell) {
    if (SSI@hookPlain) {
        return cell;
    }

    new
        low,
        high = SSI@hookCellCount - 1
    ;

    while (low <= high) {
        new const
            middle = (low + high) >>> 1,
            value  = SSI@hookCells[middle][0]
        ;

        if (value == cell) {
            return SSI@hookCells[middle][1];
        }

        if (value < cell) {
            low = middle + 1;
        } else {
            high = middle - 1;
        }
    }

    return -1;
}

static stock SSI_HooksLengthInternal(opcode, address) {
    switch (opcode) {
        case SSI_OP_CASETBL: {
            return 3 + 2 * SSI@Amx_Read(address + 4);
        }
        case SSI_OP_SWITCH: {
            return 2;
        }
    }

    if (!(0 < opcode < sizeof SSI@amxOperands)) {
        return 0;
    }

    if (SSI@amxOperands[opcode] == -1) {
        return 0;
    }

    return 1 + SSI@amxOperands[opcode];
}

static stock SSI_HooksSharedInternal() {
    SSI@hookCopy = SSI@hookAt;
    SSI_HooksOpInternal(SSI_OP_LOAD_S_PRI);
    SSI_HooksEmitInternal(8);
    SSI_HooksOpInternal(SSI_OP_JZER);

    new const
        skip = SSI@hookAt++
    ;

    SSI_HooksOpInternal(SSI_OP_MOVE_ALT);
    SSI_HooksOpInternal(SSI_OP_LCTRL);
    SSI_HooksEmitInternal(4);
    SSI_HooksOpInternal(SSI_OP_SUB);
    SSI_HooksOpInternal(SSI_OP_SCTRL);
    SSI_HooksEmitInternal(4);
    SSI_HooksOpInternal(SSI_OP_XCHG);
    SSI_HooksOpInternal(SSI_OP_STOR_PRI);

    new const
        patch = SSI@hookAt++
    ;

    SSI_HooksOpInternal(SSI_OP_LCTRL);
    SSI_HooksEmitInternal(5);
    SSI_HooksOpInternal(SSI_OP_ADD_C);
    SSI_HooksEmitInternal(12);
    SSI_HooksOpInternal(SSI_OP_MOVS);
    SSI_HooksPatchInternal(patch, SSI@amxCode + SSI@hookStart + SSI@hookAt * 4);
    SSI_HooksEmitInternal(0);
    SSI_HooksPatchInternal(skip, SSI_HooksHereInternal(SSI@hookAt));
    SSI_HooksOpInternal(SSI_OP_PUSH_C);
    SSI_HooksEmitInternal(-4);
    SSI_HooksOpInternal(SSI_OP_LOAD_S_PRI);
    SSI_HooksEmitInternal(-8);
    SSI_HooksOpInternal(SSI_OP_SCTRL);
    SSI_HooksEmitInternal(6);

    new
        rare[2]
    ;

    for (new mode; mode != 2; ++mode) {
        if (mode == 0) {
            SSI@hookRareOr = SSI@hookAt;
        } else {
            SSI@hookRareAnd = SSI@hookAt;
        }

        SSI_HooksOpInternal(SSI_OP_ZERO_ALT);
        SSI_HooksOpInternal(SSI_OP_JSLESS);
        rare[mode] = SSI@hookAt++;
        SSI_HooksOpInternal(SSI_OP_LOAD_S_ALT);
        SSI_HooksEmitInternal(-4);
        SSI_HooksOpInternal(mode == 0 ? SSI_OP_OR : SSI_OP_AND);
        SSI_HooksOpInternal(SSI_OP_STOR_S_PRI);
        SSI_HooksEmitInternal(-4);
        SSI_HooksOpInternal(SSI_OP_POP_PRI);
        SSI_HooksOpInternal(SSI_OP_SCTRL);
        SSI_HooksEmitInternal(6);
    }

    SSI_HooksPatchInternal(rare[0], SSI_HooksHereInternal(SSI@hookAt));
    SSI_HooksPatchInternal(rare[1], SSI_HooksHereInternal(SSI@hookAt));
    SSI_HooksOpInternal(SSI_OP_INVERT);
    SSI@hookTail = SSI@hookAt;
    SSI_HooksOpInternal(SSI_OP_MOVE_ALT);
    SSI_HooksOpInternal(SSI_OP_LCTRL);
    SSI_HooksEmitInternal(5);
    SSI_HooksOpInternal(SSI_OP_SCTRL);
    SSI_HooksEmitInternal(4);
    SSI_HooksOpInternal(SSI_OP_MOVE_PRI);
    SSI_HooksOpInternal(SSI_OP_RETN);
    SSI@hookNeutral[0] = SSI@hookAt;
    SSI_HooksOpInternal(SSI_OP_PROC);
    SSI_HooksOpInternal(SSI_OP_ZERO_PRI);
    SSI_HooksOpInternal(SSI_OP_RETN);
    SSI@hookNeutral[1] = SSI@hookAt;
    SSI_HooksOpInternal(SSI_OP_PROC);
    SSI_HooksOpInternal(SSI_OP_CONST_PRI);
    SSI_HooksEmitInternal(1);
    SSI_HooksOpInternal(SSI_OP_RETN);
}

static stock SSI_HooksStateInternal(address, neutral) {
    if (SSI@hookSwitch == 0) {
        return;
    }

    new
        code = address + SSI@amxCode
    ;

    while (SSI@Amx_Read(code) == SSI@amxOpcode[SSI_OP_BREAK]) {
        code += 4;
    }

    if (SSI@Amx_Read(code) != SSI@amxOpcode[SSI_OP_LOAD_PRI]) {
        return;
    }

    if (SSI@Amx_Read(code + 8) != SSI@hookSwitch) {
        return;
    }

    new const
        table = SSI@Amx_Read(code + 12) - SSI@amxDelta + SSI@amxCode
    ;

    if (SSI@Amx_Read(table) != SSI@hookCasetbl) {
        return;
    }

    new const
        fallback = SSI@Amx_Read(table + 8) - SSI@amxDelta + SSI@amxCode
    ;

    if (SSI@Amx_Read(fallback) != SSI@amxOpcode[SSI_OP_HALT]) {
        return;
    }

    if (SSI@Amx_Read(fallback + 4) != SSI_AMX_ERR_INVSTATE) {
        return;
    }

    SSI@Amx_Write(table + 8, SSI_HooksHereInternal(SSI@hookNeutral[neutral]));
}

static stock SSI_HooksCallTargetInternal(address, defaultReturn) {
    SSI_HooksOpInternal(SSI_OP_CALL);
    SSI_HooksEmitInternal(address + SSI@amxDelta);

    if (defaultReturn == 1) {
        SSI_HooksOpInternal(SSI_OP_CONST_ALT);
        SSI_HooksEmitInternal(1);
        SSI_HooksOpInternal(SSI_OP_JEQ);
        SSI_HooksEmitInternal(SSI_HooksHereInternal(SSI@hookAt + 3));
        SSI_HooksOpInternal(SSI_OP_CALL);
        SSI_HooksEmitInternal(SSI_HooksHereInternal(SSI@hookRareAnd));
    } else {
        SSI_HooksOpInternal(SSI_OP_JZER);
        SSI_HooksEmitInternal(SSI_HooksHereInternal(SSI@hookAt + 3));
        SSI_HooksOpInternal(SSI_OP_CALL);
        SSI_HooksEmitInternal(SSI_HooksHereInternal(SSI@hookRareOr));
    }
}

static stock SSI_HooksCallbackInternal(index, name[], size = sizeof name) {
    new
        length
    ;

    while (length != size - 1 && (name[length] = SSI_HooksByteInternal(index, 2 + length)) != EOS) {
        ++length;
    }

    name[length - 2] = EOS;

    new const
        suffix = strfind(name, "@")
    ;

    if (suffix == -1) {
        return length - 2;
    }

    name[suffix] = EOS;

    return suffix;
}

static stock bool:SSI_HooksEndsInternal(name) {
    return SSI@Amx_ReadByte(name) == '@' || SSI@Amx_ReadByte(name + 2) == EOS;
}

static stock bool:SSI_HooksSameInternal(index, const callback[], length) {
    new const
        name = SSI@Amx_PublicName(index) + 2
    ;

    return SSI@Amx_StartsWith(name, callback) && SSI_HooksEndsInternal(name + length);
}

static stock SSI_HooksGroupInternal(kind, const callback[], length) {
    new
        count,
        first,
        last
    ;

    if (SSI@hookBound[kind] != SSI@hookBound[kind + 1]) {
        new
            name[66]
        ;

        format(name, sizeof name, "@%i%s", kind, callback);

        for (new index = SSI_HooksLowInternal(name); index != SSI@hookBound[kind + 1]; ++index) {
            new const
                start = SSI@Amx_PublicName(index) + 2
            ;

            if (!SSI@Amx_StartsWith(start, callback)) {
                break;
            }

            if (!SSI_HooksEndsInternal(start + length)) {
                continue;
            }

            if (count == 0) {
                first = index;
            }

            ++count;
            last = index + 1;
        }
    }

    SSI@hookGroup[kind][E_SSI_HOOK_FIRST] = first;
    SSI@hookGroup[kind][E_SSI_HOOK_LAST]  = last;
    SSI@hookGroup[kind][E_SSI_HOOK_MIXED] = last - first != count;
}

static stock bool:SSI_HooksLeadsInternal(first, const callback[], length) {
    if (first != SSI@hookBound[SSI_HOOK_EARLY] && SSI_HooksSameInternal(first - 1, callback, length)) {
        return false;
    }

    new
        leader
    ;

    for (new kind = sizeof SSI@hookGroup - 1; kind >= 0; --kind) {
        SSI_HooksGroupInternal(kind, callback, length);

        if (SSI@hookGroup[kind][E_SSI_HOOK_FIRST] != SSI@hookGroup[kind][E_SSI_HOOK_LAST]) {
            leader = SSI@hookGroup[kind][E_SSI_HOOK_FIRST];
        }
    }

    return first == leader;
}

static stock SSI_HooksChainInternal(const callback[], length, original, defaultReturn) {
    new const
        start = SSI@hookAt
    ;

    SSI_HooksOpInternal(SSI_OP_PROC);
    SSI_HooksOpInternal(SSI_OP_PUSH_C);
    SSI_HooksEmitInternal(defaultReturn);
    SSI_HooksOpInternal(SSI_OP_CALL);
    SSI_HooksEmitInternal(SSI_HooksHereInternal(SSI@hookCopy));

    for (new kind; kind != sizeof SSI@hookGroup; ++kind) {
        if (kind == SSI_HOOK_LATE && original != -1) {
            SSI_HooksCallTargetInternal(SSI@Amx_Read(SSI@Amx_Public(original)), defaultReturn);
        }

        new
            previous = -1
        ;

        for (;;) {
            new
                address = cellmax
            ;

            for (new i = SSI@hookGroup[kind][E_SSI_HOOK_FIRST]; i != SSI@hookGroup[kind][E_SSI_HOOK_LAST]; ++i) {
                if (SSI@hookGroup[kind][E_SSI_HOOK_MIXED] && !SSI_HooksSameInternal(i, callback, length)) {
                    continue;
                }

                new const
                    here = SSI@Amx_Read(SSI@Amx_Public(i))
                ;

                if (previous < here < address) {
                    address = here;
                }
            }

            if (address == cellmax) {
                break;
            }

            previous = address;

            if (!SSI@hookCounting) {
                SSI_HooksStateInternal(address, defaultReturn);
            }

            SSI_HooksCallTargetInternal(address, defaultReturn);
        }
    }

    SSI_HooksOpInternal(SSI_OP_LOAD_S_PRI);
    SSI_HooksEmitInternal(-4);
    SSI_HooksOpInternal(SSI_OP_JUMP);
    SSI_HooksEmitInternal(SSI_HooksHereInternal(SSI@hookTail));

    return SSI@hookStart + start * 4;
}

static stock SSI_HooksSortInternal() {
    for (new i = 1; i != SSI@amxPublicCount; ++i) {
        if (SSI_HooksCompareInternal(i - 1, i) <= 0) {
            continue;
        }

        new const
            address = SSI@Amx_Read(SSI@Amx_Public(i)),
            name    = SSI@Amx_Read(SSI@Amx_Public(i) + 4)
        ;

        new
            j = i
        ;

        while (j != 0) {
            new const
                before = SSI@Amx_Public(j - 1),
                a      = SSI@amxBase + SSI@Amx_Read(before + 4),
                b      = SSI@amxBase + name
            ;

            new
                order
            ;

            for (new k; ; ++k) {
                new const
                    x = SSI@Amx_ReadByte(a + k),
                    y = SSI@Amx_ReadByte(b + k)
                ;

                order = x - y;

                if (order != 0) {
                    break;
                }

                if (x == 0) {
                    break;
                }
            }

            if (order <= 0) {
                break;
            }

            SSI@Amx_Write(SSI@Amx_Public(j), SSI@Amx_Read(before));
            SSI@Amx_Write(SSI@Amx_Public(j) + 4, SSI@Amx_Read(before + 4));
            --j;
        }

        SSI@Amx_Write(SSI@Amx_Public(j), address);
        SSI@Amx_Write(SSI@Amx_Public(j) + 4, name);
    }
}

static stock SSI_HooksBlankInternal() {
    return 0;
}

static stock bool:SSI_HooksSilentInternal(address) {
    new
        blank = __addressof(SSI_HooksBlankInternal) + SSI@amxCode,
        code = address + SSI@amxCode
    ;

    for (new i; i != 8; ++i) {
        new const
            cell = SSI@Amx_Read(blank)
        ;

        if (SSI@Amx_Read(code) != cell) {
            return false;
        }

        if (SSI_HooksDecodeInternal(cell) == SSI_OP_RETN) {
            return true;
        }

        blank += 4;
        code += 4;
    }

    return false;
}

static stock SSI_HooksBuildInternal(bool:apply) {
    new
        callback[64],
        name[72],
        bool:renamed
    ;

    for (new first = SSI@hookBound[SSI_HOOK_EARLY]; first != SSI@hookBound[SSI_HOOK_FUNCTION]; ++first) {
        new const
            length = SSI_HooksCallbackInternal(first, callback)
        ;

        if (!SSI_HooksLeadsInternal(first, callback, length)) {
            continue;
        }

        new
            defaultReturn = _:SSI_HooksServerInternal(callback)
        ;

        format(name, sizeof name, "@Hr_%s", callback);

        new const
            setter    = SSI_HooksFindInternal(name),
            bool:init = SSI@Equal(callback, "OnGameModeInit") || SSI@Equal(callback, "OnFilterScriptInit")
        ;

        if (setter != -1) {
            defaultReturn = _:(SSI_HooksCallInternal(SSI@Amx_Read(SSI@Amx_Public(setter))) == 1);
        }

        if (init) {
            format(name, sizeof name, "SSI@H_%s", callback);
        } else {
            format(name, sizeof name, "%s", callback);
        }

        new const
            original = SSI_HooksFindInternal(name),
            entry    = (original == -1) ? 0 : SSI@Amx_Read(SSI@Amx_Public(original)),
            called   = (!init && original != -1 && defaultReturn == 0 && SSI_HooksSilentInternal(entry)) ? -1 : original,
            chain    = SSI_HooksChainInternal(callback, length, called, defaultReturn)
        ;

        if (!apply) {
            continue;
        }

        if (init) {
            if (callback[2] == 'G') {
                SSI@hookGameModeInit = chain;
            } else {
                SSI@hookFilterScriptInit = chain;
            }
        } else if (original != -1) {
            SSI@Amx_Write(SSI@Amx_Public(original), chain);

            if (called == -1) {
                SSI@Amx_Write(SSI@amxCode + entry, SSI@amxOpcode[SSI_OP_JUMP]);
                SSI@Amx_Write(SSI@amxCode + entry + 4, chain + SSI@amxDelta);
            }
        } else {
            SSI@Amx_Write(SSI@Amx_Public(first), chain);
            renamed = true;
        }
    }

    if (!apply) {
        return;
    }

    if (SSI@hookGameModeInit == 0) {
        new const
            original = SSI_HooksFindInternal("SSI@H_OnGameModeInit")
        ;

        if (original != -1) {
            SSI@hookGameModeInit = SSI@Amx_Read(SSI@Amx_Public(original));
        }
    }

    if (SSI@hookFilterScriptInit == 0) {
        new const
            original = SSI_HooksFindInternal("SSI@H_OnFilterScriptInit")
        ;

        if (original != -1) {
            SSI@hookFilterScriptInit = SSI@Amx_Read(SSI@Amx_Public(original));
        }
    }

    if (!renamed) {
        return;
    }

    new const
        low  = SSI@hookStart,
        high = SSI@hookStart + SSI@hookCapacity * 4
    ;

    for (new i = SSI@hookBound[SSI_HOOK_EARLY]; i != SSI@hookBound[SSI_HOOK_FUNCTION]; ++i) {
        if (!(low <= SSI@Amx_Read(SSI@Amx_Public(i)) < high)) {
            continue;
        }

        new const
            nameOffset = SSI@Amx_Read(SSI@Amx_Public(i) + 4),
            length     = SSI_HooksCallbackInternal(i, callback)
        ;

        SSI@Amx_WriteByte(SSI@amxBase + nameOffset + 2 + length, 0);
        SSI@Amx_Write(SSI@Amx_Public(i) + 4, nameOffset + 2);
    }

    SSI_HooksSortInternal();
}

static stock bool:SSI_HooksSameTargetInternal(left, right) {
    if (SSI@hookFunction[left][E_SSI_HOOK_NATIVE] != SSI@hookFunction[right][E_SSI_HOOK_NATIVE]) {
        return false;
    }

    return SSI@hookFunction[left][E_SSI_HOOK_TARGET] == SSI@hookFunction[right][E_SSI_HOOK_TARGET];
}

static stock SSI_HooksAddInternal(code) {
    new const
        body = SSI@Amx_Read(code + 12) - SSI@amxDelta
    ;

    new
        k = SSI@hookFunctions++
    ;

    while (k != 0 && SSI@hookFunction[k - 1][E_SSI_HOOK_BODY] > body) {
        SSI@hookFunction[k] = SSI@hookFunction[--k];
    }

    SSI@hookFunction[k][E_SSI_HOOK_TARGET] = SSI@Amx_Read(code + 4);
    SSI@hookFunction[k][E_SSI_HOOK_NATIVE] = SSI@Amx_Read(code) == SSI@amxOpcode[SSI_OP_SYSREQ_C];
    SSI@hookFunction[k][E_SSI_HOOK_BODY]   = body;
}

static stock bool:SSI_HooksCollectInternal() {
    SSI_HooksBoundsInternal();

    for (new i = SSI@hookBound[SSI_HOOK_FUNCTION]; i != SSI@hookBound[SSI_HOOK_KINDS]; ++i) {
        new const
            entry  = SSI@Amx_Read(SSI@Amx_Public(i)) + SSI@amxCode,
            table  = SSI@Amx_Read(entry + 12) - SSI@amxDelta + SSI@amxCode,
            states = SSI@Amx_Read(table + 4)
        ;

        if (SSI@Amx_Read(entry + 8) != SSI@hookSwitch) {
            SSI_HooksUnknownInternal(entry - SSI@amxCode);

            return false;
        }

        if (SSI@hookFunctions + states > SSI_HOOKS_FUNCTIONS) {
            SSI_HooksTooManyInternal(SSI@hookFunctions + states);

            return false;
        }

        for (new j; j != states; ++j) {
            SSI_HooksAddInternal(SSI@Amx_Entry(SSI@Amx_Read(table + 16 + j * 8) - SSI@amxDelta) + SSI@amxCode);
        }
    }

    for (new k; k != SSI@hookFunctions; ++k) {
        SSI@hookFunction[k][E_SSI_HOOK_NEXT] = -1;
        SSI@hookFunction[k][E_SSI_HOOK_HEAD] = SSI@hookFunction[k][E_SSI_HOOK_BODY];

        for (new j = k - 1; j >= 0; --j) {
            if (SSI_HooksSameTargetInternal(j, k)) {
                SSI@hookFunction[k][E_SSI_HOOK_NEXT] = SSI@hookFunction[j][E_SSI_HOOK_BODY];
                break;
            }
        }

        for (new j = SSI@hookFunctions - 1; j > k; --j) {
            if (SSI_HooksSameTargetInternal(j, k)) {
                SSI@hookFunction[k][E_SSI_HOOK_HEAD] = SSI@hookFunction[j][E_SSI_HOOK_BODY];
                break;
            }
        }
    }

    return SSI@hookFunctions != 0;
}

static stock SSI_HooksTargetInternal(bool:isNative, target, current) {
    if (current != -1 && SSI@hookFunction[current][E_SSI_HOOK_NATIVE] == isNative && SSI@hookFunction[current][E_SSI_HOOK_TARGET] == target) {
        return SSI@hookFunction[current][E_SSI_HOOK_NEXT];
    }

    for (new k; k != SSI@hookFunctions; ++k) {
        if (SSI@hookFunction[k][E_SSI_HOOK_NATIVE] == isNative && SSI@hookFunction[k][E_SSI_HOOK_TARGET] == target) {
            return SSI@hookFunction[k][E_SSI_HOOK_HEAD];
        }
    }

    return -1;
}

static stock SSI_HooksNativeInternal(address) {
    new const
        natives = SSI@amxBase + SSI@Amx_Header(36)
    ;

    for (new k; k != SSI@hookFunctions; ++k) {
        if (!SSI@hookFunction[k][E_SSI_HOOK_NATIVE]) {
            continue;
        }

        if (SSI@Amx_Read(natives + SSI@hookFunction[k][E_SSI_HOOK_TARGET] * SSI@amxPublicSize) == address) {
            return SSI@hookFunction[k][E_SSI_HOOK_TARGET];
        }
    }

    return -1;
}

static stock SSI_HooksSysreqInternal(previous, address, index, current) {
    new const
        target = SSI_HooksTargetInternal(true, index, current)
    ;

    if (target == -1) {
        return;
    }

    if (SSI_HooksDecodeInternal(SSI@Amx_Read(previous)) != SSI_OP_PUSH_C) {
        return;
    }

    if (SSI_HooksDecodeInternal(SSI@Amx_Read(address + 8)) != SSI_OP_STACK) {
        return;
    }

    SSI@Amx_Write(address, SSI@amxOpcode[SSI_OP_CALL]);
    SSI@Amx_Write(address + 4, target + SSI@amxDelta);
    SSI@Amx_Write(address + 12, SSI@Amx_Read(address + 12) - SSI@Amx_Read(previous + 4) - 4);
}

static stock SSI_HooksRedirectInternal(address, current) {
    new const
        target = SSI_HooksTargetInternal(false, SSI@Amx_Read(address + 4), current)
    ;

    if (target != -1) {
        SSI@Amx_Write(address + 4, target + SSI@amxDelta);
    }
}

static stock SSI_HooksWalkInternal() {
    new const
        end = SSI@amxCode + SSI@Amx_Header(16) - SSI@Amx_Header(12)
    ;

    new
        address = SSI@amxCode,
        previous = SSI@amxCode,
        current = -1,
        next
    ;

    while (address < end) {
        new const
            opcode = SSI_HooksDecodeInternal(SSI@Amx_Read(address)),
            length = SSI_HooksLengthInternal(opcode, address)
        ;

        if (length == 0) {
            SSI_HooksUnknownInternal(address - SSI@amxCode);

            return;
        }

        switch (opcode) {
            case SSI_OP_PROC: {
                while (next != SSI@hookFunctions && SSI@hookFunction[next][E_SSI_HOOK_BODY] < address - SSI@amxCode) {
                    ++next;
                }

                current = (next != SSI@hookFunctions && SSI@hookFunction[next][E_SSI_HOOK_BODY] == address - SSI@amxCode) ? next : -1;
            }
            case SSI_OP_SYSREQ_C: {
                SSI_HooksSysreqInternal(previous, address, SSI@Amx_Read(address + 4), current);
            }
            case SSI_OP_SYSREQ_D: {
                SSI_HooksSysreqInternal(previous, address, SSI_HooksNativeInternal(SSI@Amx_Read(address + 4)), current);
            }
            case SSI_OP_CALL: {
                SSI_HooksRedirectInternal(address, current);
            }
        }

        previous = address;
        address += length * 4;
    }
}

static stock SSI_HooksReadyInternal() {
    if (SSI@hookReady) {
        return;
    }

    SSI@hookReady = true;

    if (!SSI@Amx_Ready()) {
        SSI_HooksUnknownInternal(-1);

        return;
    }

    SSI_HooksOpcodesInternal();

    new
        address = __addressof(SSI_HooksSpaceInternal) + SSI@amxCode
    ;

    while (SSI@Amx_Read(address) != SSI@amxOpcode[SSI_OP_NOP]) {
        address += 4;
    }

    new
        end = address
    ;

    while (SSI@Amx_Read(end) == SSI@amxOpcode[SSI_OP_NOP] || SSI@Amx_Read(end) == SSI@amxOpcode[SSI_OP_BREAK]) {
        end += 4;
    }

    SSI@hookStart = address - SSI@amxCode;
    SSI@hookCapacity = (end - address) / 4;
    SSI@hookCounting = true;
    SSI_HooksBoundsInternal();
    SSI_HooksSharedInternal();
    SSI_HooksBuildInternal(false);

    if (SSI@hookAt > SSI@hookCapacity) {
        SSI_HooksFullInternal(SSI@hookAt);

        return;
    }

    SSI@hookCounting = false;
    SSI@hookAt = 0;
    SSI_HooksSharedInternal();
    SSI_HooksBuildInternal(true);

    if (SSI_HooksCollectInternal()) {
        SSI_HooksWalkInternal();
    }
}

/**
 * # Calls
 */

public OnGameModeInit() {
    SSI_HooksReadyInternal();

    return SSI_HooksCallInternal(SSI@hookGameModeInit);
}

#if defined _ALS_OnGameModeInit
    #undef OnGameModeInit
#else
    #define _ALS_OnGameModeInit
#endif
#define OnGameModeInit SSI@H_OnGameModeInit

forward SSI@H_OnGameModeInit();

public OnFilterScriptInit() {
    SSI_HooksReadyInternal();

    return SSI_HooksCallInternal(SSI@hookFilterScriptInit);
}

#if defined _ALS_OnFilterScriptInit
    #undef OnFilterScriptInit
#else
    #define _ALS_OnFilterScriptInit
#endif
#define OnFilterScriptInit SSI@H_OnFilterScriptInit

forward SSI@H_OnFilterScriptInit();
