#include "simulator.h"
#include "level.h"
#include "logger.h"
#include "viewer_iface.h"
#include <iostream>
#include <filesystem>
#include <system_error>
using namespace std;

int main() {
    int playerFloor = 1;
    int playerRoom = 1;
    int energy = INITIAL_ENERGY;
    int time = INITIAL_TIME;
    int score = INITIAL_SCORE;
    char inventory[MAX_INVENTORY_CAPACITY];
    int inventoryCount = 0;
    int emergencyTripsLeft = 0;
    bool objectives[NUM_OBJECTIVES] = {false};
    char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1];
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR] = {0};
    const char* mapFile = BUILDING_FILE_PATH;
    const char* initStateFile = INITIAL_STATE_PATH;
    std::error_code dirError;
    std::filesystem::create_directories(OUTPUT_DIR_PATH, dirError);
    if (dirError) {
        cerr << "Warning: could not create " << OUTPUT_DIR_PATH << " (saving may fail)\n";
    }
    if (!loadBuildingMap(mapFile, horizontalConn, roomEntities, entityCounts)) {
        cerr << "Error: Could not load " << mapFile << "\n";
        return 1;
    }
    if (!loadInitialState(initStateFile, playerFloor, playerRoom, energy, time, score, inventory,
                          inventoryCount, objectives, emergencyTripsLeft)) {
        cerr << "Error: Could not load " << initStateFile << "\n";
        return 1;
    }
    cout << "===========================================\n";
    cout << " THE LAST TRAIN - SIMULATION INITIALIZED   \n";
    cout << "===========================================\n";
    runSimulation(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, objectives,
                  emergencyTripsLeft, horizontalConn, roomEntities, entityCounts);
    return 0;
}