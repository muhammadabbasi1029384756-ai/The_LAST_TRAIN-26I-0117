#include "logger.h"
#include "util.h"
#include "state.h"
#include "physics.h"
#include <iostream>
#include <fstream>
#include <cstring>
#include <cstdlib>
using namespace std;
void resetLoadedState(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
bool objectives[NUM_OBJECTIVES],
char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
inventoryCount = 0;
for (int idx = 0; idx < MAX_INVENTORY_CAPACITY; idx++) {
inventory[idx] = ENT_NONE;}
for (int idx = 0; idx < NUM_OBJECTIVES; idx++) {
objectives[idx] = false;}
for (int fl = 0; fl < NUM_FLOORS; fl++) {
for (int rm = 0; rm < ROOMS_PER_FLOOR; rm++) {
entityCounts[fl][rm] = 0;
for (int slot = 0; slot < MAX_ENTITIES_PER_ROOM; slot++) {
roomEntities[fl][rm][slot] = ENT_NONE;}
}
}
}
bool saveGameStateToFile(const char* filename,
int playerFloor, int playerRoom,
int energy, int time, int score,
const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft,
const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
ofstream outFile(filename);
if (!outFile) {
return false;
}
outFile << "PLAYER_FLOOR: " << playerFloor << endl;
outFile << "PLAYER_ROOM: " << playerRoom << endl;
outFile << "ENERGY: " << energy << endl;
outFile << "TIME: " << time << endl;
outFile << "SCORE: " << score << endl;
outFile << "EMERGENCY_TRIPS: " << emergencyTripsLeft << endl;
outFile << "INVENTORY: ";
if (inventoryCount <= 0) {
outFile << "NONE";} 
else {
for (int idx = 0; idx < inventoryCount; idx++) {
outFile << inventory[idx];}
}
outFile << endl;
outFile << "OBJECTIVES: ";
for (int idx = 0; idx < NUM_OBJECTIVES; idx++) {
outFile << (objectives[idx] ? '1' : '0');}
outFile << endl;
for (int fl = 0; fl < NUM_FLOORS; fl++) {
for (int rm = 0; rm < ROOMS_PER_FLOOR; rm++) {
outFile << "ROOM_" << (fl + 1) << "_" << (rm + 1) << ": ";
int count = entityCounts[fl][rm];
if (count <= 0) {
outFile << "NONE";} 
else {
for (int slot = 0; slot < count; slot++) {
outFile << roomEntities[fl][rm][slot];}
}
outFile << endl;}
}
outFile.close();
return true;}
bool loadGameStateFromFile(const char* filename,
int& playerFloor, int& playerRoom,
int& energy, int& time, int& score,
char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
ifstream inFile(filename);
if (!inFile) {
return false;}
resetLoadedState(inventory, inventoryCount, objectives, roomEntities, entityCounts);
bool hasFloor = false;
bool hasRoom = false;
bool hasObj = false;
char buf[MAX_LINE_LEN];
while (inFile.getline(buf, MAX_LINE_LEN)) {
char* sep = strchr(buf, ':');
if (sep == nullptr) {
continue;}
*sep = '\0';
char* valStr = sep + 1;
trimWhitespace(buf);
trimWhitespace(valStr);
if (stringEquals(buf, "PLAYER_FLOOR")) {
int num = atoi(valStr);
if (num < 1 || num > NUM_FLOORS) {
inFile.close();
return false;}
playerFloor = num;
hasFloor = true;
} else if (stringEquals(buf, "PLAYER_ROOM")) {
int num = atoi(valStr);
if (num < 1 || num > ROOMS_PER_FLOOR) {
inFile.close();
return false;}
playerRoom = num;
hasRoom = true;
} else if (stringEquals(buf, "ENERGY")) {
energy = clampInt(atoi(valStr), 0, MAX_ENERGY);
} else if (stringEquals(buf, "TIME")) {
time = clampInt(atoi(valStr), 0, MAX_TIME);
} else if (stringEquals(buf, "SCORE")) {
int parsed = atoi(valStr);
score = (parsed < 0) ? 0 : parsed;
} else if (stringEquals(buf, "EMERGENCY_TRIPS")) {
emergencyTripsLeft = clampInt(atoi(valStr), 0, 3);
} else if (stringEquals(buf, "INVENTORY")) {
if (!stringEquals(valStr, "NONE")) {
for (int idx = 0; valStr[idx] != '\0'; idx++) {
addItem(inventory, inventoryCount, valStr[idx]);}
}
} else if (stringEquals(buf, "OBJECTIVES")) {
if ((int)strlen(valStr) < NUM_OBJECTIVES) {
inFile.close();
return false;}
for (int idx = 0; idx < NUM_OBJECTIVES; idx++) {
objectives[idx] = (valStr[idx] == '1');}
hasObj = true;
} else if (strncmp(buf, "ROOM_", 5) == 0 && strlen(buf) >= 8) {
int fl = buf[5] - '0';
int rm = buf[7] - '0';
if (fl >= 1 && fl <= NUM_FLOORS && rm >= 1 && rm <= ROOMS_PER_FLOOR) {
if (!stringEquals(valStr, "NONE")) {
for (int idx = 0; valStr[idx] != '\0' && entityCounts[fl - 1][rm - 1] < MAX_ENTITIES_PER_ROOM; idx++) {
int pos = entityCounts[fl - 1][rm - 1];
roomEntities[fl - 1][rm - 1][pos] = valStr[idx];
entityCounts[fl - 1][rm - 1] = pos + 1;}
}
}
}
}
inFile.close();
return (hasFloor && hasRoom && hasObj);}
void writeGameSummaryReport(const char* filename,
int score, int remainingEnergy, int remainingTime,
const bool objectives[NUM_OBJECTIVES], bool victory) {
ofstream reportOut(filename);
if (!reportOut) {
cout << "Could not write summary to " << filename << endl;
return;}
const char* taskNames[OBJ_MISSION_WON] = {
"Master Key collected",
"Clue digit 4 found",
"Clue digit 2 found",
"Clue digit 7 found",
"Cabinet unlocked with code 427",
"Train Key acquired",
"Fuse collected",
"Fuse installed at Control Panel",
"Lift Pass collected",
"Lift 2 restored",
"Passenger rescued",
"Cat Carrier collected",
"Cat secured",
"Train prepared and boarded"};
reportOut << "===========================================" << endl;
reportOut << " THE LAST TRAIN - GAME SUMMARY" << endl;
reportOut << "===========================================" << endl;
reportOut << "Outcome          : " << (victory ? "VICTORY" : "DEFEAT") << endl;
reportOut << "Final Score      : " << score << " / 520" << endl;
reportOut << "Energy Remaining : " << remainingEnergy << " / " << MAX_ENERGY << endl;
reportOut << "Time Remaining   : " << remainingTime << " / " << MAX_TIME << endl;
reportOut << "-------------------------------------------" << endl;
reportOut << " OBJECTIVES" << endl;
reportOut << "-------------------------------------------" << endl;
int doneCount = 0;
for (int idx = 0; idx < OBJ_MISSION_WON; idx++) {
if (objectives[idx]) {
reportOut << " [X] " << taskNames[idx] << endl;
doneCount++;} else {
reportOut << " [ ] " << taskNames[idx] << endl;}
}
reportOut << "-------------------------------------------" << endl;
reportOut << " SESSION AUDIT" << endl;
reportOut << "-------------------------------------------" << endl;
reportOut << "Objectives completed : " << doneCount << " / " << OBJ_MISSION_WON << endl;
const char* reasonText = "Player quit before finishing.";
if (victory) {
reasonText = "Mission completed.";} 
else if (remainingEnergy <= 0) {
reasonText = "Energy depleted.";} 
else if (remainingTime <= 0) {
reasonText = "Time depleted.";}
reportOut << "Result               : " << reasonText << endl;
reportOut << "===========================================" << endl;
reportOut.close();
}