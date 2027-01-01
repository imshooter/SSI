#define SSI_TESTS
#define SSI_TEST_EXIT

#include <open.mp>
#include <SSI\async>
#include <SSI\test>
#include <SSI\hooks>

forward @After(AsyncTask:asyncTask);
public @After(AsyncTask:asyncTask) {
    AsyncTask_SetResult(asyncTask, 0);
}

AsyncTask:After(interval) {
    new const
        AsyncTask:asyncTask = AsyncTask_New(true)
    ;

    SetTimerEx("@After", interval, false, "i", _:asyncTask);

    return asyncTask;
}

static
    gBot = INVALID_PLAYER_ID,
    AsyncTask:gAsyncTask = INVALID_ASYNC_TASK,
    gVehicle = INVALID_VEHICLE_ID
;

ForPlayer(playerid) {
    Test_Log(await AsyncTask_Own(playerid, gAsyncTask));
}

ForVehicle(vehicleid) {
    Test_Log(await AsyncTask_Own(Vehicle:vehicleid, gAsyncTask));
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
    gAsyncTask = AsyncTask_New(true);
    ForPlayer(gBot);
    ASSERT_EQ(AsyncTask_Waiting(), 1);
    CallLocalFunction("OnPlayerDisconnect", "ii", gBot, 0);
    ASSERT_EQ(AsyncTask_Waiting(), 0);
    ASSERT_FALSE(AsyncTask_IsValid(gAsyncTask));
    ASSERT_FALSE(AsyncTask_SetResult(gAsyncTask, 1));
}

test DestroyedVehicleDropsIt() {
    gVehicle   = CreateVehicle(411, 0.0, 0.0, 3.0, 0.0, 1, 1, -1);
    gAsyncTask = AsyncTask_New(true);
    ForVehicle(gVehicle);
    ASSERT_EQ(AsyncTask_Waiting(), 1);
    DestroyVehicle(gVehicle);
    ASSERT_EQ(AsyncTask_Waiting(), 0);
    ASSERT_FALSE(AsyncTask_IsValid(gAsyncTask));
}

test OwnedGoesOnWhileOwnerStays() {
    gAsyncTask = AsyncTask_New(true);
    ForPlayer(gBot);
    AsyncTask_SetResult(gAsyncTask, 7);
    ASSERT_LOG({7});
    ASSERT_EQ(AsyncTask_Count(), 0);
}

test FreeOwnedCounts() {
    gAsyncTask = AsyncTask_New();
    AsyncTask_Own(gBot, gAsyncTask);
    ASSERT_EQ(AsyncTask_FreeOwned(gBot), 1);
    ASSERT_FALSE(AsyncTask_IsValid(gAsyncTask));
}

test OwnerListsKeepTheirOrder() {
    new
        AsyncTask:asyncTasks[4]
    ;

    for (new i; i != 4; ++i) {
        asyncTasks[i] = AsyncTask_New();
    }

    AsyncTask_Own(Vehicle:900, asyncTasks[0]);
    AsyncTask_Own(Vehicle:900, asyncTasks[1]);
    AsyncTask_Own(Vehicle:900 + 64, asyncTasks[2]);
    AsyncTask_Own(Vehicle:900, asyncTasks[3]);
    ASSERT(AsyncTask_Delete(asyncTasks[1]));
    ASSERT_EQ(AsyncTask_FreeOwned(Vehicle:900), 2);
    ASSERT_FALSE(AsyncTask_IsValid(asyncTasks[0]));
    ASSERT_FALSE(AsyncTask_IsValid(asyncTasks[3]));
    ASSERT(AsyncTask_IsValid(asyncTasks[2]));
    AsyncTask_Own(Vehicle:901, asyncTasks[2]);
    ASSERT_EQ(AsyncTask_FreeOwned(Vehicle:900 + 64), 0);
    ASSERT_EQ(AsyncTask_FreeOwned(Vehicle:901), 1);
    ASSERT_EQ(AsyncTask_Count(), 0);
}

test OwnerSyntaxGoesOn() {
    Test_Async(2000);
    ForOwnerSyntax(5);
    ASSERT_EQ(AsyncTask_Waiting(), 1);
    SetTimer("@OwnerSyntaxCheck", 100, false);
}

forward @OwnerSyntaxCheck();
public @OwnerSyntaxCheck() {
    ASSERT_LOG({0});
    ASSERT_EQ(AsyncTask_Waiting(), 0);
    ASSERT_EQ(AsyncTask_Count(), 0);
    Test_Done();
}

main() {
}
