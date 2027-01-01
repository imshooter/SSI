#if defined _INC_SSI_VEHICLE_FREIGHT
    #endinput
#endif
#define _INC_SSI_VEHICLE_FREIGHT

#include <open.mp>
#include <streamer>
#include <3DAndreas>

#include <SSI\bits>
#include <SSI\collection>
#include <SSI\hooks>

/**
 * Freight that rides in the back of a vehicle, each piece in a slot of a grid
 * set for that vehicle. A slot is where the bottom of a piece stands, so
 * pieces of any model stand on the floor.
 *
 *     SetVehicleFreight(vehicleid, 2, 3, -0.500, -0.430, -0.093, 1.050, 1.050);
 *     AddVehicleFreight(vehicleid, 1558);
 *
 * - The slots go from the front left one to the right, then back row by row.
 * - A piece is a streamer object attached to the vehicle. Pieces go away when
 *   the vehicle respawns or is destroyed, and the grid stays until then.
 * - With `SSI\vehicle\forklift` included first, a vehicle whose freight is open
 *   takes a crate a forklift lowers onto its floor: the crate goes in when
 *   its bottom comes down to the floor, from `FORKLIFT_DROP_GAP` above it to
 *   `FREIGHT_FLOOR_REACH` under it. The forklift faces a side the vehicle
 *   opens from, within `FREIGHT_FACING` degrees. Where the forks cannot pass
 *   that side the crate may stay outside the vehicle, its edge at most
 *   `FREIGHT_REACH` from the end of the vehicle model. On a flat bed the
 *   forks reach over, and half the crate at least is over the outer slots on
 *   that side. Walls round a floor hold the forks up, so there the crate goes
 *   in once its bottom comes down to their top. Towards the sides it is not
 *   brought from, its centre stays over the slots. Brought from an end of the
 *   vehicle, the crate goes to the free slot furthest in, and from a side to
 *   the nearest. A stack of two takes two free slots of one row, side by side,
 *   or the next slot by the same rule when no row has two. `OnCrateLoad` can
 *   refuse a crate, once each time it is lowered, and the crate or the stack
 *   is then put down as usual.
 */

/**
 * # Header
 */

#if !defined MAX_FREIGHT_SLOTS
    #define MAX_FREIGHT_SLOTS (12)
#endif

#if !defined FREIGHT_REACH
    #define FREIGHT_REACH (0.05)
#endif

#if !defined FREIGHT_FACING
    #define FREIGHT_FACING (15.0)
#endif

#if !defined FREIGHT_FLOOR_REACH
    #define FREIGHT_FLOOR_REACH (0.05)
#endif

enum FREIGHT_SIDE: (<<= 1) {
    FREIGHT_SIDE_NONE = 0,
    FREIGHT_SIDE_BACK = 1,
    FREIGHT_SIDE_FRONT,
    FREIGHT_SIDE_LEFT,
    FREIGHT_SIDE_RIGHT
};

static enum _:E_FREIGHT_DATA {
    E_FREIGHT_COLUMNS,
    E_FREIGHT_ROWS,
    Float:E_FREIGHT_X,
    Float:E_FREIGHT_Y,
    Float:E_FREIGHT_FLOOR,
    Float:E_FREIGHT_RIM,
    Float:E_FREIGHT_COLUMN_GAP,
    Float:E_FREIGHT_ROW_GAP,
    Float:E_FREIGHT_RIGHT,
    Float:E_FREIGHT_BACK,
    Float:E_FREIGHT_HALF_WIDTH,
    Float:E_FREIGHT_HALF_LENGTH,
    Float:E_FREIGHT_RADIUS,
    FREIGHT_SIDE:E_FREIGHT_SIDES,
    bool:E_FREIGHT_BED,
    E_FREIGHT_COUNT,
    STREAMER_TAG_OBJECT:E_FREIGHT_OBJECT[MAX_FREIGHT_SLOTS]
};

static
    gFreightData[MAX_VEHICLES][E_FREIGHT_DATA],
    Collection:FreightOpen<MAX_VEHICLES>
;

#define FreightOpen:SSI@tag _:

#if defined _INC_SSI_VEHICLE_FORKLIFT
    static
        Bits:FreightRefused<MAX_CRATES>
    ;

    static stock const FREIGHT_SIDE:gFreightFacedSide[] = {
        FREIGHT_SIDE_FRONT,
        FREIGHT_SIDE_LEFT,
        FREIGHT_SIDE_BACK,
        FREIGHT_SIDE_RIGHT,
        FREIGHT_SIDE_FRONT
    };
#endif

/**
 * # Functions
 */

/**
 * @brief      Set the grid of slots in the back of a vehicle. Freight already
 *             in it goes away.
 *
 * @param      vehicleid  The vehicle.
 * @param      columns    Slots side by side.
 * @param      rows       Slots one behind the other.
 * @param      x          X of the front left slot, from the vehicle.
 * @param      y          Y of the front left slot, from the vehicle.
 * @param      floor      Height of the floor, from the vehicle.
 * @param      columnGap  Distance between columns, to the right.
 * @param      rowGap     Distance between rows, backwards.
 * @param      sides      The sides a forklift loads it from.
 * @param      bed        `true` for a flat bed the forks reach over, so a
 *                        crate is lowered over the slots.
 * @param      rim        Height of the walls round the floor, such as a
 *                        tailgate, from the floor.
 *
 * @return     - `true` it was set
 *             - `false` when:
 *                 + the vehicle does not exist
 *                 + `columns` or `rows` is below 1
 *                 + there are more than `MAX_FREIGHT_SLOTS` slots
 */
forward bool:SetVehicleFreight(vehicleid, columns, rows, Float:x, Float:y, Float:floor, Float:columnGap, Float:rowGap, FREIGHT_SIDE:sides = FREIGHT_SIDE_BACK, bool:bed = false, Float:rim = 0.0);

/**
 * @brief      Put a piece of freight in the back of a vehicle.
 *
 * @param      vehicleid  The vehicle.
 * @param      modelid    Model of the piece, which stands on the floor.
 * @param      slot       The slot, or `-1` for the first free one.
 *
 * @return     - the slot
 *             - `-1` when:
 *                 + the vehicle has no grid
 *                 + the slot is taken or out of the grid
 *                 + every slot is taken
 */
forward AddVehicleFreight(vehicleid, modelid, slot = -1);

/**
 * @brief      Take a piece of freight out of the back of a vehicle.
 *
 * @param      vehicleid  The vehicle.
 * @param      slot       The slot.
 *
 * @return     - `true` it was taken out
 *             - `false` the slot is empty or out of the grid
 */
forward bool:RemoveVehicleFreight(vehicleid, slot);

/**
 * @brief      Take all the freight out of the back of a vehicle. The grid
 *             stays.
 *
 * @param      vehicleid  The vehicle.
 *
 * @return     - `true` it was emptied
 *             - `false` the vehicle has no grid
 */
forward bool:ClearVehicleFreight(vehicleid);

/**
 * @brief      How many pieces of freight a vehicle carries.
 *
 * @param      vehicleid  The vehicle.
 *
 * @return     How many.
 */
forward GetVehicleFreightCount(vehicleid);

/**
 * @brief      How many slots the grid of a vehicle has.
 *
 * @param      vehicleid  The vehicle.
 *
 * @return     - how many
 *             - `0` it has no grid
 */
forward GetVehicleFreightSlots(vehicleid);

/**
 * @brief      The object of a piece of freight.
 *
 * @param      vehicleid  The vehicle.
 * @param      slot       The slot.
 *
 * @return     - the object
 *             - `INVALID_STREAMER_ID` the slot is empty or out of the grid
 */
forward STREAMER_TAG_OBJECT:GetVehicleFreightObject(vehicleid, slot);

/**
 * @brief      Where the floor of a slot is in the world.
 *
 * @param      vehicleid  The vehicle.
 * @param      slot       The slot.
 * @param      x          Reads back the position on the X axis.
 * @param      y          Reads back the position on the Y axis.
 * @param      z          Reads back the height of the floor.
 *
 * @return     - `true` the outputs were written
 *             - `false` the slot is out of the grid
 */
forward bool:GetVehicleFreightPos(vehicleid, slot, &Float:x, &Float:y, &Float:z);

/**
 * @brief      Open or close the back of a vehicle to forklifts.
 *
 * @param      vehicleid  The vehicle.
 * @param      open       `true` takes crates.
 *
 * @return     - `true` it was set
 *             - `false` the vehicle has no grid
 */
forward bool:SetVehicleFreightOpen(vehicleid, bool:open);

/**
 * @brief      Whether the back of a vehicle takes crates from forklifts.
 *
 * @param      vehicleid  The vehicle.
 *
 * @return     - `true` it does
 *             - `false` it does not
 */
forward bool:IsVehicleFreightOpen(vehicleid);

/**
 * # Events
 */

#if defined _INC_SSI_VEHICLE_FORKLIFT
    /**
     * @brief      A forklift is lowering a crate into the back of a vehicle.
     *             A stack gives a call for the bottom crate, then one for the
     *             top crate, and either refuses both.
     *
     * @param      crateid      The crate.
     * @param      forkliftid   The forklift.
     * @param      vehicleid    The vehicle.
     * @param      slot         The slot it goes to.
     *
     * @return     - `0` it is loaded
     *             - `1` it is not
     */
    event OnCrateLoad(Crate:crateid, forkliftid, vehicleid, slot);

    /**
     * @brief      A crate is in the back of a vehicle as freight. The crate
     *             still exists here and is destroyed after, unless a handler
     *             destroyed it. A stack gives a call for the bottom crate,
     *             then one for the top crate.
     *
     * @param      crateid      The crate.
     * @param      forkliftid   The forklift.
     * @param      vehicleid    The vehicle.
     * @param      slot         Its slot.
     */
    event OnCrateLoaded(Crate:crateid, forkliftid, vehicleid, slot);
#endif

/**
 * # Internal
 */

static stock ResetFreightInternal(vehicleid) {
    ClearVehicleFreight(vehicleid);

    gFreightData[vehicleid][E_FREIGHT_COLUMNS] = 0;
    gFreightData[vehicleid][E_FREIGHT_ROWS]    = 0;

    Collection_Remove(FreightOpen, vehicleid);
}

static stock GetSlotOffsetInternal(vehicleid, slot, &Float:x, &Float:y) {
    new const
        columns         = gFreightData[vehicleid][E_FREIGHT_COLUMNS],
        Float:left      = gFreightData[vehicleid][E_FREIGHT_X],
        Float:front     = gFreightData[vehicleid][E_FREIGHT_Y],
        Float:columnGap = gFreightData[vehicleid][E_FREIGHT_COLUMN_GAP],
        Float:rowGap    = gFreightData[vehicleid][E_FREIGHT_ROW_GAP]
    ;

    x = left + float(slot % columns) * columnGap;
    y = front - float(slot / columns) * rowGap;
}

#if defined _INC_SSI_VEHICLE_FORKLIFT
    static stock RankSlotInternal(slot, Float:score, &first, &Float:firstScore, &second, &Float:secondScore) {
        if (first == -1 || score > firstScore) {
            second      = first;
            secondScore = firstScore;
            first       = slot;
            firstScore  = score;

            return;
        }

        if (second == -1 || score > secondScore) {
            second      = slot;
            secondScore = score;
        }
    }
#endif

/**
 * # External
 */

stock bool:SetVehicleFreight(vehicleid, columns, rows, Float:x, Float:y, Float:floor, Float:columnGap, Float:rowGap, FREIGHT_SIDE:sides = FREIGHT_SIDE_BACK, bool:bed = false, Float:rim = 0.0) {
    if (!IsValidVehicle(vehicleid)) {
        return false;
    }

    if (columns < 1) {
        return false;
    }

    if (rows < 1) {
        return false;
    }

    if (columns * rows > MAX_FREIGHT_SLOTS) {
        return false;
    }

    new
        Float:width,
        Float:length,
        Float:height
    ;

    GetVehicleModelInfo(GetVehicleModel(vehicleid), VEHICLE_MODEL_INFO_SIZE, width, length, height);

    new const
        Float:right      = x + float(columns - 1) * columnGap,
        Float:back       = y - float(rows - 1) * rowGap,
        Float:halfWidth  = width * 0.5,
        Float:halfLength = length * 0.5,
        Float:radius     = VectorSize(halfWidth, halfLength, 0.0) + FREIGHT_REACH
    ;

    ClearVehicleFreight(vehicleid);

    gFreightData[vehicleid][E_FREIGHT_COLUMNS]     = columns;
    gFreightData[vehicleid][E_FREIGHT_ROWS]        = rows;
    gFreightData[vehicleid][E_FREIGHT_X]           = x;
    gFreightData[vehicleid][E_FREIGHT_Y]           = y;
    gFreightData[vehicleid][E_FREIGHT_FLOOR]       = floor;
    gFreightData[vehicleid][E_FREIGHT_RIM]         = rim;
    gFreightData[vehicleid][E_FREIGHT_COLUMN_GAP]  = columnGap;
    gFreightData[vehicleid][E_FREIGHT_ROW_GAP]     = rowGap;
    gFreightData[vehicleid][E_FREIGHT_RIGHT]       = right;
    gFreightData[vehicleid][E_FREIGHT_BACK]        = back;
    gFreightData[vehicleid][E_FREIGHT_HALF_WIDTH]  = halfWidth;
    gFreightData[vehicleid][E_FREIGHT_HALF_LENGTH] = halfLength;
    gFreightData[vehicleid][E_FREIGHT_RADIUS]      = radius;
    gFreightData[vehicleid][E_FREIGHT_SIDES]       = sides;
    gFreightData[vehicleid][E_FREIGHT_BED]         = bed;

    return true;
}

stock AddVehicleFreight(vehicleid, modelid, slot = -1) {
    if (!(0 <= vehicleid < MAX_VEHICLES)) {
        return -1;
    }

    new const
        slots = GetVehicleFreightSlots(vehicleid)
    ;

    if (slot == -1) {
        while (++slot != slots && gFreightData[vehicleid][E_FREIGHT_OBJECT][slot] != STREAMER_TAG_OBJECT:INVALID_STREAMER_ID) {}
    }

    if (!(0 <= slot < slots)) {
        return -1;
    }

    if (gFreightData[vehicleid][E_FREIGHT_OBJECT][slot] != STREAMER_TAG_OBJECT:INVALID_STREAMER_ID) {
        return -1;
    }

    new
        Float:slotX,
        Float:slotY,
        Float:minX,
        Float:minY,
        Float:minZ,
        Float:maxX,
        Float:maxY,
        Float:maxZ
    ;

    GetSlotOffsetInternal(vehicleid, slot, slotX, slotY);
    A3D_GetModelBoundingBox(modelid, minX, minY, minZ, maxX, maxY, maxZ);

    new const
        Float:standZ = gFreightData[vehicleid][E_FREIGHT_FLOOR] - minZ
    ;

    new const
        STREAMER_TAG_OBJECT:objectid = CreateDynamicObject(modelid, 0.0, 0.0, -50.0, 0.0, 0.0, 0.0)
    ;

    AttachDynamicObjectToVehicle(objectid, vehicleid, slotX, slotY, standZ, 0.0, 0.0, 0.0);

    gFreightData[vehicleid][E_FREIGHT_OBJECT][slot] = objectid;
    gFreightData[vehicleid][E_FREIGHT_COUNT]       += 1;

    return slot;
}

stock bool:RemoveVehicleFreight(vehicleid, slot) {
    if (!(0 <= vehicleid < MAX_VEHICLES)) {
        return false;
    }

    if (!(0 <= slot < MAX_FREIGHT_SLOTS)) {
        return false;
    }

    if (gFreightData[vehicleid][E_FREIGHT_OBJECT][slot] == STREAMER_TAG_OBJECT:INVALID_STREAMER_ID) {
        return false;
    }

    DestroyDynamicObject(gFreightData[vehicleid][E_FREIGHT_OBJECT][slot]);

    gFreightData[vehicleid][E_FREIGHT_OBJECT][slot] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
    gFreightData[vehicleid][E_FREIGHT_COUNT]       -= 1;

    return true;
}

stock bool:ClearVehicleFreight(vehicleid) {
    if (!(0 <= vehicleid < MAX_VEHICLES)) {
        return false;
    }

    if (gFreightData[vehicleid][E_FREIGHT_COLUMNS] == 0) {
        return false;
    }

    for (new i; i != MAX_FREIGHT_SLOTS; ++i) {
        if (gFreightData[vehicleid][E_FREIGHT_OBJECT][i] != STREAMER_TAG_OBJECT:INVALID_STREAMER_ID) {
            DestroyDynamicObject(gFreightData[vehicleid][E_FREIGHT_OBJECT][i]);

            gFreightData[vehicleid][E_FREIGHT_OBJECT][i] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        }
    }

    gFreightData[vehicleid][E_FREIGHT_COUNT] = 0;

    return true;
}

stock GetVehicleFreightCount(vehicleid) {
    if (!(0 <= vehicleid < MAX_VEHICLES)) {
        return 0;
    }

    return gFreightData[vehicleid][E_FREIGHT_COUNT];
}

stock GetVehicleFreightSlots(vehicleid) {
    if (!(0 <= vehicleid < MAX_VEHICLES)) {
        return 0;
    }

    return gFreightData[vehicleid][E_FREIGHT_COLUMNS] * gFreightData[vehicleid][E_FREIGHT_ROWS];
}

stock STREAMER_TAG_OBJECT:GetVehicleFreightObject(vehicleid, slot) {
    if (!(0 <= slot < GetVehicleFreightSlots(vehicleid))) {
        return STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
    }

    return gFreightData[vehicleid][E_FREIGHT_OBJECT][slot];
}

stock bool:GetVehicleFreightPos(vehicleid, slot, &Float:x, &Float:y, &Float:z) {
    if (!(0 <= slot < GetVehicleFreightSlots(vehicleid))) {
        return false;
    }

    new
        Float:slotX,
        Float:slotY
    ;

    GetSlotOffsetInternal(vehicleid, slot, slotX, slotY);

    return A3D_GetVehicleOffsetPosition(vehicleid, slotX, slotY, gFreightData[vehicleid][E_FREIGHT_FLOOR], x, y, z);
}

stock bool:SetVehicleFreightOpen(vehicleid, bool:open) {
    if (!(0 <= vehicleid < MAX_VEHICLES)) {
        return false;
    }

    if (gFreightData[vehicleid][E_FREIGHT_COLUMNS] == 0) {
        return false;
    }

    if (open) {
        Collection_Add(FreightOpen, vehicleid);
    } else {
        Collection_Remove(FreightOpen, vehicleid);
    }

    return true;
}

stock bool:IsVehicleFreightOpen(vehicleid) {
    return (0 <= vehicleid < MAX_VEHICLES) && Collection_Contains(FreightOpen, vehicleid);
}

/**
 * # Calls
 */

#if defined _INC_SSI_VEHICLE_FORKLIFT
    hook OnCrateLower(Crate:crateid, forkliftid, Float:x, Float:y, Float:z) {
        if (Bits_Test(FreightRefused, crateid)) {
            return 0;
        }

        if (Collection_Count(FreightOpen) == 0) {
            return 0;
        }

        new
            Float:width,
            Float:depth,
            Float:heading
        ;

        GetCrateSize(crateid, width, depth);
        GetVehicleZAngle(forkliftid, heading);

        new const
            Crate:aboveid = GetCrateAbove(crateid),
            bool:stack    = aboveid != INVALID_CRATE_ID,
            worldid       = GetVehicleVirtualWorld(forkliftid),
            Float:size    = (width > depth) ? width : depth,
            Float:half    = size * 0.5
        ;

        foreach (new vehicleid : FreightOpen) {
            if (GetVehicleVirtualWorld(vehicleid) != worldid) {
                continue;
            }

            new
                Float:vehicleX,
                Float:vehicleY,
                Float:vehicleZ,
                Float:angle
            ;

            GetVehiclePos(vehicleid, vehicleX, vehicleY, vehicleZ);

            if (VectorSize(x - vehicleX, y - vehicleY, 0.0) > gFreightData[vehicleid][E_FREIGHT_RADIUS] + size) {
                continue;
            }

            GetVehicleZAngle(vehicleid, angle);

            new const
                Float:facing = heading - angle,
                Float:turn   = facing - float(floatround(facing / 360.0)) * 360.0,
                quarter      = floatround(turn / 90.0)
            ;

            if (floatabs(turn - float(quarter) * 90.0) > FREIGHT_FACING) {
                continue;
            }

            new const
                FREIGHT_SIDE:from = gFreightFacedSide[quarter + 2]
            ;

            if (!(gFreightData[vehicleid][E_FREIGHT_SIDES] & from)) {
                continue;
            }

            new
                Float:offsetX,
                Float:offsetY,
                Float:offsetZ
            ;

            A3D_GetVehiclePositionOffset(vehicleid, x, y, z, offsetX, offsetY, offsetZ);

            new const
                Float:floor = gFreightData[vehicleid][E_FREIGHT_FLOOR],
                Float:rim   = gFreightData[vehicleid][E_FREIGHT_RIM]
            ;

            if (!(floor - FREIGHT_FLOOR_REACH <= offsetZ <= floor + rim + FORKLIFT_DROP_GAP)) {
                continue;
            }

            new const
                columns          = gFreightData[vehicleid][E_FREIGHT_COLUMNS],
                rows             = gFreightData[vehicleid][E_FREIGHT_ROWS],
                Float:left       = gFreightData[vehicleid][E_FREIGHT_X],
                Float:front      = gFreightData[vehicleid][E_FREIGHT_Y],
                Float:right      = gFreightData[vehicleid][E_FREIGHT_RIGHT],
                Float:back       = gFreightData[vehicleid][E_FREIGHT_BACK],
                Float:columnGap  = gFreightData[vehicleid][E_FREIGHT_COLUMN_GAP],
                Float:rowGap     = gFreightData[vehicleid][E_FREIGHT_ROW_GAP],
                Float:halfWidth  = gFreightData[vehicleid][E_FREIGHT_HALF_WIDTH],
                Float:halfLength = gFreightData[vehicleid][E_FREIGHT_HALF_LENGTH],
                bool:bed         = gFreightData[vehicleid][E_FREIGHT_BED]
            ;

            new const
                Float:sideGap = (columnGap * 0.5 > half) ? columnGap * 0.5 : half,
                Float:endGap  = (rowGap * 0.5 > half) ? rowGap * 0.5 : half,
                Float:bodyX   = halfWidth + half + FREIGHT_REACH,
                Float:bodyY   = halfLength + half + FREIGHT_REACH
            ;

            new const
                Float:openLeft  = bed ? left - sideGap - half : -bodyX,
                Float:openRight = bed ? right + sideGap + half : bodyX,
                Float:openBack  = bed ? back - endGap - half : -bodyY,
                Float:openFront = bed ? front + endGap + half : bodyY
            ;

            new const
                Float:minX = (from == FREIGHT_SIDE_LEFT) ? openLeft : left - sideGap,
                Float:maxX = (from == FREIGHT_SIDE_RIGHT) ? openRight : right + sideGap,
                Float:minY = (from == FREIGHT_SIDE_BACK) ? openBack : back - endGap,
                Float:maxY = (from == FREIGHT_SIDE_FRONT) ? openFront : front + endGap
            ;

            if (!(minX <= offsetX <= maxX)) {
                continue;
            }

            if (!(minY <= offsetY <= maxY)) {
                continue;
            }

            new const
                bool:end     = from == FREIGHT_SIDE_BACK || from == FREIGHT_SIDE_FRONT,
                Float:inward = (from == FREIGHT_SIDE_FRONT) ? -100.0 : 100.0
            ;

            new
                Float:firstScore,
                Float:secondScore,
                Float:pairScore,
                first      = -1,
                second     = -1,
                pairFirst  = -1,
                pairSecond = -1
            ;

            for (new row, i, Float:slotY = front; row != rows; ++row, slotY -= rowGap) {
                new
                    Float:rowFirstScore,
                    Float:rowSecondScore,
                    rowFirst  = -1,
                    rowSecond = -1
                ;

                for (new column, Float:slotX = left; column != columns; ++column, ++i, slotX += columnGap) {
                    if (gFreightData[vehicleid][E_FREIGHT_OBJECT][i] != STREAMER_TAG_OBJECT:INVALID_STREAMER_ID) {
                        continue;
                    }

                    new const
                        Float:aside = floatabs(slotX - offsetX),
                        Float:score = end ? slotY * inward - aside : -VectorSize(offsetX - slotX, offsetY - slotY, 0.0)
                    ;

                    RankSlotInternal(i, score, first, firstScore, second, secondScore);
                    RankSlotInternal(i, score, rowFirst, rowFirstScore, rowSecond, rowSecondScore);
                }

                if (rowSecond != -1 && (pairFirst == -1 || rowFirstScore > pairScore)) {
                    pairScore  = rowFirstScore;
                    pairFirst  = rowFirst;
                    pairSecond = rowSecond;
                }
            }

            if (first == -1) {
                continue;
            }

            new const
                bool:paired = stack && pairFirst != -1,
                slot        = paired ? pairFirst : first,
                topSlot     = paired ? pairSecond : second
            ;

            if (stack && topSlot == -1) {
                continue;
            }

            if (call OnCrateLoad(crateid, forkliftid, vehicleid, slot)) {
                Bits_Let(FreightRefused, crateid);

                return 0;
            }

            if (stack && call OnCrateLoad(aboveid, forkliftid, vehicleid, topSlot)) {
                Bits_Let(FreightRefused, crateid);

                return 0;
            }

            AddVehicleFreight(vehicleid, GetCrateModel(crateid), slot);

            if (stack) {
                AddVehicleFreight(vehicleid, GetCrateModel(aboveid), topSlot);
            }

            call OnCrateLoaded(crateid, forkliftid, vehicleid, slot);

            if (stack) {
                call OnCrateLoaded(aboveid, forkliftid, vehicleid, topSlot);
            }

            if (stack && IsValidCrate(aboveid)) {
                DestroyCrate(aboveid);
            }

            if (IsValidCrate(crateid)) {
                DestroyCrate(crateid);
            }

            return ~1;
        }

        return 0;
    }

    hook OnCrateLifted(Crate:crateid, vehicleid) {
        Bits_Vet(FreightRefused, crateid);

        return 0;
    }

    hook OnCrateDropped(Crate:crateid, vehicleid, Crate:belowid) {
        Bits_Vet(FreightRefused, crateid);

        return 0;
    }

    hook OnCrateReturned(Crate:crateid, vehicleid) {
        Bits_Vet(FreightRefused, crateid);

        return 0;
    }
#endif

hook OnVehicleSpawn(vehicleid) {
    ClearVehicleFreight(vehicleid);

    return 1;
}

hook native CreateVehicle(modelid, Float:spawnX, Float:spawnY, Float:spawnZ, Float:angle, colour1, colour2, respawnDelay, bool:addSiren = false) {
    new const
        vehicleid = CreateVehicle(modelid, spawnX, spawnY, spawnZ, angle, colour1, colour2, respawnDelay, addSiren)
    ;

    if (vehicleid != INVALID_VEHICLE_ID) {
        ResetFreightInternal(vehicleid);
    }

    return vehicleid;
}

hook native AddStaticVehicle(modelid, Float:spawnX, Float:spawnY, Float:spawnZ, Float:angle, colour1, colour2) {
    new const
        vehicleid = AddStaticVehicle(modelid, spawnX, spawnY, spawnZ, angle, colour1, colour2)
    ;

    if (vehicleid != INVALID_VEHICLE_ID) {
        ResetFreightInternal(vehicleid);
    }

    return vehicleid;
}

hook native AddStaticVehicleEx(modelid, Float:spawnX, Float:spawnY, Float:spawnZ, Float:angle, colour1, colour2, respawnDelay, bool:addSiren = false) {
    new const
        vehicleid = AddStaticVehicleEx(modelid, spawnX, spawnY, spawnZ, angle, colour1, colour2, respawnDelay, addSiren)
    ;

    if (vehicleid != INVALID_VEHICLE_ID) {
        ResetFreightInternal(vehicleid);
    }

    return vehicleid;
}

hook native bool:DestroyVehicle(vehicleid) {
    if (0 <= vehicleid < MAX_VEHICLES) {
        ResetFreightInternal(vehicleid);
    }

    return DestroyVehicle(vehicleid);
}
