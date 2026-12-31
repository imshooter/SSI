#define SSI_TESTS
#define SSI_TEST_EXIT

#include <open.mp>
#include <SSI\async>
#include <SSI\test>
#include <SSI\hooks>

static
    gBot = INVALID_PLAYER_ID,
    Task:gTask = INVALID_TASK,
    gVehicle = INVALID_VEHICLE_ID
;

ForPlayer(playerid) {
    Test_Log(await Task_Own(playerid, gTask));
}

ForVehicle(vehicleid) {
    Test_Log(await Task_Own(Vehicle:vehicleid, gTask));
}

ForOwnerSyntax(owner) {
    Test_Log(await<Vehicle:owner> Task_Ms(0));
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
    gTask = Task_New(true);
    ForPlayer(gBot);
    ASSERT_EQ(Task_Waiting(), 1);
    CallLocalFunction("OnPlayerDisconnect", "ii", gBot, 0);
    ASSERT_EQ(Task_Waiting(), 0);
    ASSERT_FALSE(Task_IsValid(gTask));
    ASSERT_FALSE(Task_SetResult(gTask, 1));
}

test DestroyedVehicleDropsTheFunction() {
    gVehicle = CreateVehicle(411, 0.0, 0.0, 3.0, 0.0, 1, 1, -1);
    gTask = Task_New(true);
    ForVehicle(gVehicle);
    ASSERT_EQ(Task_Waiting(), 1);
    DestroyVehicle(gVehicle);
    ASSERT_EQ(Task_Waiting(), 0);
    ASSERT_FALSE(Task_IsValid(gTask));
}

test OwnedTaskGoesOnWhenItsOwnerStays() {
    gTask = Task_New(true);
    ForPlayer(gBot);
    Task_SetResult(gTask, 7);
    ASSERT_LOG({7});
    ASSERT_EQ(Task_Count(), 0);
}

test FreeOwnedCounts() {
    gTask = Task_New();
    Task_Own(gBot, gTask);
    ASSERT_EQ(Task_FreeOwned(gBot), 1);
    ASSERT_FALSE(Task_IsValid(gTask));
}

test OwnerListsKeepTheirOrder() {
    new
        Task:tasks[4]
    ;

    for (new i; i != 4; ++i) {
        tasks[i] = Task_New();
    }

    Task_Own(Vehicle:900, tasks[0]);
    Task_Own(Vehicle:900, tasks[1]);
    Task_Own(Vehicle:900 + 64, tasks[2]);
    Task_Own(Vehicle:900, tasks[3]);
    ASSERT(Task_Delete(tasks[1]));
    ASSERT_EQ(Task_FreeOwned(Vehicle:900), 2);
    ASSERT_FALSE(Task_IsValid(tasks[0]));
    ASSERT_FALSE(Task_IsValid(tasks[3]));
    ASSERT(Task_IsValid(tasks[2]));
    Task_Own(Vehicle:901, tasks[2]);
    ASSERT_EQ(Task_FreeOwned(Vehicle:900 + 64), 0);
    ASSERT_EQ(Task_FreeOwned(Vehicle:901), 1);
    ASSERT_EQ(Task_Count(), 0);
}

test OwnerSyntaxGoesOn() {
    Test_Async(2000);
    ForOwnerSyntax(5);
    ASSERT_EQ(Task_Waiting(), 1);
    SetTimer("@OwnerSyntaxCheck", 100, false);
}

forward @OwnerSyntaxCheck();
public @OwnerSyntaxCheck() {
    ASSERT_LOG({0});
    ASSERT_EQ(Task_Waiting(), 0);
    ASSERT_EQ(Task_Count(), 0);
    Test_Done();
}

main() {
}
