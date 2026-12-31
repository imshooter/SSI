#define SSI_TESTS
#define SSI_TEST_EXIT

#include <open.mp>
#include <SSI\async>
#include <SSI\test>
#include <SSI\hooks>

forward @After(Promise:promise);
public @After(Promise:promise) {
    Promise_SetResult(promise, 0);
}

Promise:After(interval) {
    new const
        Promise:promise = Promise_New(true)
    ;

    SetTimerEx("@After", interval, false, "i", _:promise);

    return promise;
}

static
    gBot = INVALID_PLAYER_ID,
    Promise:gPromise = INVALID_PROMISE,
    gVehicle = INVALID_VEHICLE_ID
;

ForPlayer(playerid) {
    Test_Log(await Promise_Own(playerid, gPromise));
}

ForVehicle(vehicleid) {
    Test_Log(await Promise_Own(Vehicle:vehicleid, gPromise));
}

ForOwnerSyntax(owner) {
    Test_Log(await<Vehicle:owner> After(0));
}

test BotConnects() {
    Test_Async(5000);
    NPC_Create("OwnerBot");
}

hook OnPlayerConnect(playerid) {
    if (IsPlayerNPC(playerid)) {
        gBot = playerid;
        Test_Done();
    }

    return 1;
}

test LeavingDropsTheFunction() {
    gPromise = Promise_New(true);
    ForPlayer(gBot);
    ASSERT_EQ(Promise_Waiting(), 1);
    CallLocalFunction("OnPlayerDisconnect", "ii", gBot, 0);
    ASSERT_EQ(Promise_Waiting(), 0);
    ASSERT_FALSE(Promise_IsValid(gPromise));
    ASSERT_FALSE(Promise_SetResult(gPromise, 1));
}

test DestroyedVehicleDropsTheFunction() {
    gVehicle = CreateVehicle(411, 0.0, 0.0, 3.0, 0.0, 1, 1, -1);
    gPromise = Promise_New(true);
    ForVehicle(gVehicle);
    ASSERT_EQ(Promise_Waiting(), 1);
    DestroyVehicle(gVehicle);
    ASSERT_EQ(Promise_Waiting(), 0);
    ASSERT_FALSE(Promise_IsValid(gPromise));
}

test OwnedPromiseGoesOnWhenItsOwnerStays() {
    gPromise = Promise_New(true);
    ForPlayer(gBot);
    Promise_SetResult(gPromise, 7);
    ASSERT_LOG({7});
    ASSERT_EQ(Promise_Count(), 0);
}

test FreeOwnedCounts() {
    gPromise = Promise_New();
    Promise_Own(gBot, gPromise);
    ASSERT_EQ(Promise_FreeOwned(gBot), 1);
    ASSERT_FALSE(Promise_IsValid(gPromise));
}

test OwnerListsKeepTheirOrder() {
    new
        Promise:promises[4]
    ;

    for (new i; i != 4; ++i) {
        promises[i] = Promise_New();
    }

    Promise_Own(Vehicle:900, promises[0]);
    Promise_Own(Vehicle:900, promises[1]);
    Promise_Own(Vehicle:900 + 64, promises[2]);
    Promise_Own(Vehicle:900, promises[3]);
    ASSERT(Promise_Delete(promises[1]));
    ASSERT_EQ(Promise_FreeOwned(Vehicle:900), 2);
    ASSERT_FALSE(Promise_IsValid(promises[0]));
    ASSERT_FALSE(Promise_IsValid(promises[3]));
    ASSERT(Promise_IsValid(promises[2]));
    Promise_Own(Vehicle:901, promises[2]);
    ASSERT_EQ(Promise_FreeOwned(Vehicle:900 + 64), 0);
    ASSERT_EQ(Promise_FreeOwned(Vehicle:901), 1);
    ASSERT_EQ(Promise_Count(), 0);
}

test OwnerSyntaxGoesOn() {
    Test_Async(2000);
    ForOwnerSyntax(5);
    ASSERT_EQ(Promise_Waiting(), 1);
    SetTimer("@OwnerSyntaxCheck", 100, false);
}

forward @OwnerSyntaxCheck();
public @OwnerSyntaxCheck() {
    ASSERT_LOG({0});
    ASSERT_EQ(Promise_Waiting(), 0);
    ASSERT_EQ(Promise_Count(), 0);
    Test_Done();
}

main() {
}
