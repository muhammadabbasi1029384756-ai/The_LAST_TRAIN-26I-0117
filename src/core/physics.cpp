#include "physics.h"
#include "switches.h"
#include "util.h"
#include <cstdlib>
using namespace std;

bool isInsideBuilding(int fl, int rm) {
    return (fl >= 1 && fl <= NUM_FLOORS && rm >= 1 && rm <= ROOMS_PER_FLOOR);
}

bool isDirectlyConnected(int fromF, int fromR, int toF, int toR,
                         const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1], char& outConnType) {
    outConnType = CONN_NONE;
    if (!isInsideBuilding(fromF, fromR) || !isInsideBuilding(toF, toR)) {
        return false;
    }
    if (fromF == toF && fromR == toR) {
        return false;
    }
    if (fromF == toF && abs(fromR - toR) == 1) {
        int leftIdx = (fromR < toR) ? (fromR - 1) : (toR - 1);
        char linkChar = horizontalConn[fromF - 1][leftIdx];
        if (linkChar == CONN_DOOR || linkChar == CONN_WINDOW || linkChar == CONN_LOCKED_DOOR) {
            outConnType = linkChar;
            return true;
        }
        return false;
    }
    if (fromR == 1 && toR == 1 && abs(fromF - toF) == 1) {
        bool blockedGap = (fromF == 3 && toF == 4) || (fromF == 4 && toF == 3);
        if (!blockedGap) {
            outConnType = 'S';
            return true;
        }
    }
    bool lift1Rooms = (fromR == 2 || fromR == 3) && (toR == 2 || toR == 3);
    if (lift1Rooms && canUseLift1(fromF, toF)) {
        outConnType = '1';
        return true;
    }
    if (fromR == 4 && toR == 4 && canUseLift2(fromF, toF, true, 0)) {
        outConnType = '2';
        return true;
    }
    return false;
}

bool canTraverse(int targetFloor, int targetRoom, char connType, const char inventory[MAX_INVENTORY_CAPACITY],
                 int inventoryCount, int emergencyTripsLeft, bool lift2Operational) {
    if (!isInsideBuilding(targetFloor, targetRoom)) {
        return false;
    }
    switch (connType) {
    case CONN_DOOR:
    case CONN_WINDOW:
    case 'S':
    case '1': return true;
    case CONN_LOCKED_DOOR: return unlockFloor3Door(inventory, inventoryCount);
    case '2': {
        bool normalPass = lift2Operational && hasItem(inventory, inventoryCount, ENT_LIFT_PASS);
        bool emergencyPass =
            (emergencyTripsLeft > 0) && hasItem(inventory, inventoryCount, ENT_EMERGENCY_CARD);
        return normalPass || emergencyPass;
    }
    default: return false;
    }
}

void applyResourceDelta(int& energy, int& time, int deltaEnergy, int deltaTime) {
    energy = clampInt(energy + deltaEnergy, 0, MAX_ENERGY);
    time = clampInt(time + deltaTime, 0, MAX_TIME);
}

void applyScoreDelta(int& score, int deltaScore) {
    score = score + deltaScore;
    if (score < 0) {
        score = 0;
    }
}

bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, char itemSymbol) {
    int slot = 0;
    while (slot < inventoryCount) {
        if (inventory[slot] == itemSymbol) {
            return true;
        }
        slot++;
    }
    return false;
}

bool addItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol) {
    if (inventoryCount < 0 || inventoryCount >= MAX_INVENTORY_CAPACITY) {
        return false;
    }
    inventory[inventoryCount] = itemSymbol;
    inventoryCount++;
    return true;
}

bool removeItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol) {
    int matchPos = -1;
    for (int idx = 0; idx < inventoryCount; idx++) {
        if (inventory[idx] == itemSymbol) {
            matchPos = idx;
            break;
        }
    }
    if (matchPos == -1) {
        return false;
    }
    for (int shift = matchPos; shift < inventoryCount - 1; shift++) {
        inventory[shift] = inventory[shift + 1];
    }
    inventoryCount--;
    inventory[inventoryCount] = ENT_NONE;
    return true;
}