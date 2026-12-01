#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "level.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include <iostream>
#include <cstdio>
#include <cstring>
#include <cstdlib>
using namespace std;

bool removeRoomEntity(char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int& entityCount,
                      int floorIdx, int roomIdx, char symbol) {
    for (int i = 0; i < entityCount; i++) {
        if (roomEntities[floorIdx][roomIdx][i] == symbol) {
            for (int j = i; j < entityCount - 1; j++) {
                roomEntities[floorIdx][roomIdx][j] = roomEntities[floorIdx][roomIdx][j + 1];
            }
            entityCount--;
            roomEntities[floorIdx][roomIdx][entityCount] = ENT_NONE;
            return true;
        }
    }
    return false;
}

void printHelpMenu() {
    cout << "Commands:" << endl;
    cout << "  move <floor> <room>  - Move to an adjacent connected room" << endl;
    cout << "  inspect              - Inspect current room for clues and items" << endl;
    cout << "  collect <symbol>     - Pick up an item by its symbol" << endl;
    cout << "  use <symbol>         - Use an item from your inventory" << endl;
    cout << "  unlock <code>        - Unlock the security cabinet in F5-R1" << endl;
    cout << "  objectives           - Show mission checklist" << endl;
    cout << "  save                 - Save game to " << SAVEGAME_PATH << endl;
    cout << "  load                 - Load game from " << SAVEGAME_PATH << endl;
    cout << "  help                 - Show this command list" << endl;
    cout << "  quit                 - Exit and write summary report" << endl;
}

bool handleMoveCommand(int targetFloor, int targetRoom, int& currentFloor, int& currentRoom, int& energy,
                       int& time, const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                       const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                       int& emergencyTripsLeft, bool lift2Operational) {
    char connType = CONN_NONE;
    if (!isDirectlyConnected(currentFloor, currentRoom, targetFloor, targetRoom, horizontalConn, connType)) {
        cout << "Cannot move directly to F" << targetFloor << "-R" << targetRoom << "." << endl;
        return false;
    }
    if (!canTraverse(targetFloor, targetRoom, connType, inventory, inventoryCount, emergencyTripsLeft,
                     lift2Operational)) {
        if (connType == CONN_LOCKED_DOOR) {
            cout << "The door is locked. You need the Master Key (<)." << endl;
        } else if (connType == '2') {
            cout << "Lift 2 requires either Fuse + Lift Pass, or Emergency Access Card with trips left."
                 << endl;
        } else {
            cout << "Passage is blocked." << endl;
        }
        return false;
    }
    if (connType == CONN_WINDOW) {
        applyResourceDelta(energy, time, COST_MOVE_WINDOW_ENERGY, COST_MOVE_WINDOW_TIME);
    } else if (connType == '1' || connType == '2') {
        applyResourceDelta(energy, time, COST_MOVE_LIFT_ENERGY, COST_MOVE_LIFT_TIME);
        bool hasNormalLift2 = lift2Operational && hasItem(inventory, inventoryCount, ENT_LIFT_PASS);
        if (connType == '2' && !hasNormalLift2) {
            emergencyTripsLeft--;
            cout << "Used 1 Lift 2 emergency trip. Remaining: " << emergencyTripsLeft << endl;
        }
    } else {
        applyResourceDelta(energy, time, COST_MOVE_ORDINARY_ENERGY, COST_MOVE_ORDINARY_TIME);
    }
    currentFloor = targetFloor;
    currentRoom = targetRoom;
    cout << "Moved to F" << currentFloor << "-R" << currentRoom << "." << endl;
    return true;
}

bool handleInspectCommand(int currentFloor, int currentRoom, int& energy, int& time,
                          const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int entityCount, bool objectives[NUM_OBJECTIVES], int& score) {
    applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);
    renderRoomDetails(currentFloor, currentRoom, roomEntities, entityCount);
    for (int i = 0; i < entityCount; i++) {
        char sym = roomEntities[currentFloor - 1][currentRoom - 1][i];
        if (sym == ENT_CLUE_4 && !objectives[OBJ_CLUE_4]) {
            objectives[OBJ_CLUE_4] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            cout << "Discovered Clue Digit 4! (+" << SCORE_CLUE_FOUND << " pts)" << endl;
        } else if (sym == ENT_CLUE_2 && !objectives[OBJ_CLUE_2]) {
            objectives[OBJ_CLUE_2] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            cout << "Discovered Clue Digit 2! (+" << SCORE_CLUE_FOUND << " pts)" << endl;
        } else if (sym == ENT_CLUE_7 && !objectives[OBJ_CLUE_7]) {
            objectives[OBJ_CLUE_7] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            cout << "Discovered Clue Digit 7! (+" << SCORE_CLUE_FOUND << " pts)" << endl;
        }
    }
    return true;
}

bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom, int& energy, int& time,
                          int& score, char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int& entityCount, char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                          bool objectives[NUM_OBJECTIVES]) {
    int f = currentFloor - 1;
    int r = currentRoom - 1;
    int foundIndex = -1;
    for (int i = 0; i < entityCount; i++) {
        if (roomEntities[f][r][i] == itemSymbol) {
            foundIndex = i;
            break;
        }
    }
    if (foundIndex == -1) {
        cout << "Item [" << itemSymbol << "] is not in this room." << endl;
        return false;
    }
    if (itemSymbol == ENT_CAT || itemSymbol == ENT_PASSENGER || itemSymbol == ENT_CONTROL_PANEL ||
        itemSymbol == ENT_CLUE_4 || itemSymbol == ENT_CLUE_2 || itemSymbol == ENT_CLUE_7) {
        cout << getEntityName(itemSymbol) << " cannot be picked up directly." << endl;
        return false;
    }
    if (itemSymbol == ENT_CABINET_TRAIN_KEY && !objectives[OBJ_CABINET_UNLOCKED]) {
        cout << "The cabinet is locked! Find all 3 clues and use 'unlock 427' first." << endl;
        return false;
    }
    bool isInstantPickup = (itemSymbol == ENT_ENERGY_PACK || itemSymbol == ENT_EMERGENCY_TOOLKIT ||
                            itemSymbol == ENT_OBSERVATION_TOKEN);
    if (!isInstantPickup) {
        if (!addItem(inventory, inventoryCount, itemSymbol)) {
            cout << "Inventory is full!" << endl;
            return false;
        }
    }
    for (int i = foundIndex; i < entityCount - 1; i++) {
        roomEntities[f][r][i] = roomEntities[f][r][i + 1];
    }
    entityCount--;
    roomEntities[f][r][entityCount] = ENT_NONE;
    applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);
    if (itemSymbol == ENT_ENERGY_PACK) {
        applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);
        cout << "Used Energy Pack! (+" << BONUS_ENERGY_PACK << " Energy)" << endl;
    } else if (itemSymbol == ENT_EMERGENCY_TOOLKIT) {
        applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);
        cout << "Used Emergency Toolkit! (+" << BONUS_EMERGENCY_TOOLKIT << " Energy)" << endl;
    } else if (itemSymbol == ENT_OBSERVATION_TOKEN) {
        applyResourceDelta(energy, time, 0, BONUS_OBSERVATION_TOKEN);
        cout << "Used Observation Token! (+" << BONUS_OBSERVATION_TOKEN << " Time)" << endl;
    } else {
        cout << "Collected " << getEntityName(itemSymbol) << "." << endl;
        if (itemSymbol == ENT_MASTER_KEY && !objectives[OBJ_MASTER_KEY]) {
            objectives[OBJ_MASTER_KEY] = true;
            applyScoreDelta(score, SCORE_KEY_COLLECT);
        } else if (itemSymbol == ENT_FUSE && !objectives[OBJ_FUSE_COLLECTED]) {
            objectives[OBJ_FUSE_COLLECTED] = true;
        } else if (itemSymbol == ENT_LIFT_PASS && !objectives[OBJ_LIFT_PASS]) {
            objectives[OBJ_LIFT_PASS] = true;
            applyScoreDelta(score, SCORE_LIFT_PASS);
            if (objectives[OBJ_FUSE_INSTALLED]) {
                objectives[OBJ_LIFT2_ACTIVE] = true;
                cout << "Lift 2 is now operational." << endl;
            }
        } else if (itemSymbol == ENT_CAT_CARRIER && !objectives[OBJ_CAT_CARRIER]) {
            objectives[OBJ_CAT_CARRIER] = true;
        } else if (itemSymbol == ENT_CABINET_TRAIN_KEY && !objectives[OBJ_TRAIN_KEY]) {
            objectives[OBJ_TRAIN_KEY] = true;
            applyScoreDelta(score, SCORE_TRAIN_KEY);
        }
    }
    return true;
}

bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom, int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES],
                      char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                      int& entityCount) {
    if (!hasItem(inventory, inventoryCount, itemSymbol)) {
        cout << "You do not have [" << itemSymbol << "] in your inventory." << endl;
        return false;
    }
    if (itemSymbol == ENT_FUSE) {
        if (currentFloor == 3 && currentRoom == 4) {
            if (installFuseControlPanel(inventory, inventoryCount, objectives, score)) {
                applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
                cout << "Fuse installed at the Control Panel. (+" << SCORE_INSTALL_FUSE << " pts)" << endl;
                if (objectives[OBJ_LIFT2_ACTIVE]) {
                    cout << "Lift 2 is now operational." << endl;
                } else {
                    cout << "Collect the Lift Pass (() to use Lift 2 normally." << endl;
                }
                return true;
            }
        }
        if (objectives[OBJ_FUSE_INSTALLED]) {
            cout << "The Fuse is already installed." << endl;
        } else {
            cout << "You must be at the Control Panel in F3-R4 to install the Fuse." << endl;
        }
        return false;
    }
    if (itemSymbol == ENT_MEDICAL_KIT) {
        if (currentFloor == 4 && currentRoom == 1 && !objectives[OBJ_PASSENGER_RESCUED]) {
            removeItem(inventory, inventoryCount, ENT_MEDICAL_KIT);
            objectives[OBJ_PASSENGER_RESCUED] = true;
            removeRoomEntity(roomEntities, entityCount, currentFloor - 1, currentRoom - 1, ENT_PASSENGER);
            applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
            applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
            cout << "Injured Passenger rescued! (+" << SCORE_RESCUE_PASSENGER << " pts)" << endl;
            return true;
        }
        cout << "Use the Medical Kit in F4-R1 to rescue the Injured Passenger." << endl;
        return false;
    }
    if (itemSymbol == ENT_CAT_CARRIER) {
        if (currentFloor == 3 && currentRoom == 3 && !objectives[OBJ_CAT_SECURED]) {
            removeItem(inventory, inventoryCount, ENT_CAT_CARRIER);
            objectives[OBJ_CAT_SECURED] = true;
            removeRoomEntity(roomEntities, entityCount, currentFloor - 1, currentRoom - 1, ENT_CAT);
            applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
            applyScoreDelta(score, SCORE_SECURE_CAT);
            cout << "Stranded Cat safely secured! (+" << SCORE_SECURE_CAT << " pts)" << endl;
            return true;
        }
        cout << "Use the Cat Carrier in F3-R3 to secure the Cat." << endl;
        return false;
    }
    if (itemSymbol == ENT_CABINET_TRAIN_KEY) {
        if (currentFloor == 5 && currentRoom == 2) {
            if (!objectives[OBJ_PASSENGER_RESCUED] || !objectives[OBJ_CAT_SECURED]) {
                cout << "Rescue the Passenger and secure the Cat before boarding the train!" << endl;
                return false;
            }
            applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
            objectives[OBJ_TRAIN_PREPARED] = true;
            objectives[OBJ_MISSION_WON] = true;
            applyScoreDelta(score, SCORE_PREPARE_TRAIN + SCORE_MISSION_VICTORY);
            cout << "Train prepared and boarded! MISSION COMPLETE!" << endl;
            return true;
        }
        cout << "Use the Train Key at the Train Boarding Platform in F5-R2." << endl;
        return false;
    }
    cout << "Nothing happens when using " << getEntityName(itemSymbol) << " here." << endl;
    return false;
}

bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom, int& energy, int& time,
                                bool objectives[NUM_OBJECTIVES], int& score,
                                char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                int& entityCount) {
    (void)roomEntities;
    (void)entityCount;
    if (currentFloor != 5 || currentRoom != 1) {
        cout << "The security cabinet is in F5-R1." << endl;
        return false;
    }
    if (objectives[OBJ_CABINET_UNLOCKED]) {
        cout << "The cabinet is already unlocked." << endl;
        return false;
    }
    if (!verifyCabinetCode(code, objectives)) {
        cout << "Invalid code or missing clue digits (need clues 4, 2, and 7)." << endl;
        return false;
    }
    objectives[OBJ_CABINET_UNLOCKED] = true;
    applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
    applyScoreDelta(score, SCORE_CABINET_UNLOCK);
    cout << "Cabinet unlocked! You can now collect the Train Key (^). (+" << SCORE_CABINET_UNLOCK << " pts)"
         << endl;
    return true;
}

bool chooseStartingRoom(int& playerFloor, int& playerRoom,
                        const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]) {
    char input[MAX_LINE_LEN];
    while (true) {
        cout << "Choose your starting room as <floor> <room> (e.g. 1 1): ";
        if (!cin.getline(input, MAX_LINE_LEN)) {
            return false;
        }
        int pickF = 0;
        int pickR = 0;
        if (sscanf(input, "%d %d", &pickF, &pickR) != 2 && sscanf(input, "F%d-R%d", &pickF, &pickR) != 2) {
            cout << "Please type two numbers, for example: 1 1" << endl;
            continue;
        }
        if (!validateStartingRoom(pickF, pickR, horizontalConn)) {
            cout << "F" << pickF << "-R" << pickR
                 << " is not a valid starting room (it must exist and reach the Train Platform)." << endl;
            continue;
        }
        playerFloor = pickF;
        playerRoom = pickR;
        cout << "Starting in F" << playerFloor << "-R" << playerRoom << "." << endl;
        return true;
    }
}

bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES]) {
    if (objectives[OBJ_MISSION_WON]) {
        return true;
    }
    if (energy <= 0 || time <= 0) {
        return true;
    }
    return false;
}

void runSimulation(int& playerFloor, int& playerRoom, int& energy, int& time, int& score,
                   char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                   bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                   char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                   char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                   int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    if (playerFloor == START_ROOM_UNSET || playerRoom == START_ROOM_UNSET) {
        if (!chooseStartingRoom(playerFloor, playerRoom, horizontalConn)) {
            cout << "No starting room chosen. Exiting." << endl;
            return;
        }
    } else if (!validateStartingRoom(playerFloor, playerRoom, horizontalConn)) {
        cout << "Error: Invalid starting room." << endl;
        return;
    }
    printHelpMenu();
    char input[MAX_LINE_LEN];
    bool running = true;
    int commandsIssued = 0;
    int commandsRejected = 0;
    while (running) {
        renderAsciiBuilding(playerFloor, playerRoom, horizontalConn, roomEntities, entityCounts);
        renderDashboard(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount,
                        emergencyTripsLeft);
        cout << endl << "> ";
        if (!cin.getline(input, MAX_LINE_LEN)) {
            break;
        }
        trimWhitespace(input);
        if (strlen(input) == 0) {
            continue;
        }
        commandsIssued++;
        bool accepted = true;
        if (strncmp(input, "move ", 5) == 0) {
            int targetF = 0;
            int targetR = 0;
            if (sscanf(input + 5, "%d %d", &targetF, &targetR) == 2) {
                accepted = handleMoveCommand(targetF, targetR, playerFloor, playerRoom, energy, time,
                                             horizontalConn, inventory, inventoryCount, emergencyTripsLeft,
                                             objectives[OBJ_LIFT2_ACTIVE]);
            } else {
                accepted = false;
                cout << "Usage: move <floor> <room>" << endl;
            }
        } else if (stringEquals(input, "inspect")) {
            accepted = handleInspectCommand(playerFloor, playerRoom, energy, time, roomEntities,
                                            entityCounts[playerFloor - 1][playerRoom - 1], objectives, score);
        } else if (strncmp(input, "collect ", 8) == 0) {
            char sym = input[8];
            accepted = handleCollectCommand(sym, playerFloor, playerRoom, energy, time, score, roomEntities,
                                            entityCounts[playerFloor - 1][playerRoom - 1], inventory,
                                            inventoryCount, objectives);
            if (accepted && sym == ENT_EMERGENCY_CARD && emergencyTripsLeft == 0) {
                emergencyTripsLeft = EMERGENCY_TRIP_LIMIT;
                cout << "Emergency Access Card grants " << EMERGENCY_TRIP_LIMIT
                     << " emergency trips on Lift 2." << endl;
            }
        } else if (strncmp(input, "use ", 4) == 0) {
            char sym = input[4];
            accepted =
                handleUseCommand(sym, playerFloor, playerRoom, energy, time, score, inventory, inventoryCount,
                                 objectives, roomEntities, entityCounts[playerFloor - 1][playerRoom - 1]);
        } else if (strncmp(input, "unlock ", 7) == 0) {
            char* code = input + 7;
            trimWhitespace(code);
            accepted =
                handleUnlockCabinetCommand(code, playerFloor, playerRoom, energy, time, objectives, score,
                                           roomEntities, entityCounts[playerFloor - 1][playerRoom - 1]);
        } else if (stringEquals(input, "objectives")) {
            renderObjectivesChecklist(objectives);
        } else if (stringEquals(input, "save")) {
            if (saveGameStateToFile(SAVEGAME_PATH, playerFloor, playerRoom, energy, time, score, inventory,
                                    inventoryCount, objectives, emergencyTripsLeft, roomEntities,
                                    entityCounts)) {
                cout << "Game saved to " << SAVEGAME_PATH << "." << endl;
            } else {
                accepted = false;
                cout << "Failed to save game to " << SAVEGAME_PATH << "." << endl;
            }
        } else if (stringEquals(input, "load")) {
            if (loadGameStateFromFile(SAVEGAME_PATH, playerFloor, playerRoom, energy, time, score, inventory,
                                      inventoryCount, objectives, emergencyTripsLeft, roomEntities,
                                      entityCounts)) {
                cout << "Game loaded from " << SAVEGAME_PATH << "." << endl;
            } else {
                accepted = false;
                cout << "Failed to load a valid save from " << SAVEGAME_PATH << "." << endl;
            }
        } else if (stringEquals(input, "help")) {
            printHelpMenu();
        } else if (stringEquals(input, "quit")) {
            cout << "Exiting simulation..." << endl;
            running = false;
        } else {
            accepted = false;
            cout << "Unknown command. Type 'help' for a list of commands." << endl;
        }
        if (!accepted) {
            commandsRejected++;
        }
        if (running && checkEndConditions(energy, time, objectives)) {
            if (objectives[OBJ_MISSION_WON]) {
                printHeader("VICTORY!");
                cout << "You rescued everyone and boarded The Last Train!" << endl;
            } else {
                objectives[OBJ_MISSION_FAILED] = true;
                printHeader("DEFEAT");
                if (energy <= 0) {
                    cout << "You ran out of Energy." << endl;
                } else {
                    cout << "You ran out of Time." << endl;
                }
            }
            running = false;
        }
    }
    writeGameSummaryReport(SUMMARY_PATH, score, energy, time, objectives, objectives[OBJ_MISSION_WON],
                           commandsIssued, commandsRejected);
    cout << "Summary report written to " << SUMMARY_PATH << "." << endl;
}