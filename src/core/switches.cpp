#include "switches.h"
#include "physics.h"
#include "util.h"
using namespace std;

bool isLift2Stop(int floorNum) {
    return (floorNum == 2 || floorNum == 4 || floorNum == 5);
}

bool canUseLift1(int fromFloor, int toFloor) {
    bool validPair = (fromFloor == 1 || fromFloor == 2) && (toFloor == 1 || toFloor == 2);
    return validPair && (fromFloor != toFloor);
}

bool canUseLift2(int fromFloor, int toFloor, bool lift2Operational, int emergencyTripsLeft) {
    if (fromFloor == toFloor) {
        return false;
    }
    if (!isLift2Stop(fromFloor) || !isLift2Stop(toFloor)) {
        return false;
    }
    return (lift2Operational || emergencyTripsLeft > 0);
}

bool unlockFloor3Door(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount) {
    bool hasKey = hasItem(inventory, inventoryCount, ENT_MASTER_KEY);
    return hasKey;
}

bool installFuseControlPanel(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                             bool objectives[NUM_OBJECTIVES], int& score) {
    if (objectives[OBJ_FUSE_INSTALLED]) {
        return false;
    }
    if (!hasItem(inventory, inventoryCount, ENT_FUSE)) {
        return false;
    }
    bool removed = removeItem(inventory, inventoryCount, ENT_FUSE);
    if (!removed) {
        return false;
    }
    objectives[OBJ_FUSE_INSTALLED] = true;
    objectives[OBJ_LIFT2_ACTIVE] = objectives[OBJ_LIFT_PASS];
    applyScoreDelta(score, SCORE_INSTALL_FUSE);
    return true;
}

bool verifyCabinetCode(const char* enteredCode, const bool objectives[NUM_OBJECTIVES]) {
    bool allCluesReady = objectives[OBJ_CLUE_4] && objectives[OBJ_CLUE_2] && objectives[OBJ_CLUE_7];
    if (!allCluesReady) {
        return false;
    }
    return stringEquals(enteredCode, "427");
}