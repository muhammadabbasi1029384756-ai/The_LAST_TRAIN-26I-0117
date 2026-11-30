#include "viewer_iface.h"
#include "util.h"
#include "level.h"
#include <iostream>
using namespace std;
const char* lookupRoomTitle(int fl, int rm) {
int code = fl * 10 + rm;
switch (code) {
case 11: return "Entrance Lobby";
case 12: return "Reception";
case 13: return "Waiting Area";
case 14: return "Utility Room";
case 21: return "Lounge";
case 22: return "Archive";
case 23: return "Lab";
case 24: return "Meeting Room";
case 31: return "Stairwell Annex";
case 32: return "Security Vestibule";
case 33: return "Animal Room";
case 34: return "Control Room";
case 41: return "First Aid Station";
case 42: return "Medical Room";
case 43: return "Maintenance Corridor";
case 44: return "Office";
case 51: return "Security Room";
case 52: return "Train Boarding Platform";
case 53: return "Storage Room";
case 54: return "Observation Deck";
default: return "Unknown";}
}
void drawProgressBar(int currentVal, int maxVal) {
int barLen = 20;
int blocks = 0;
if (maxVal > 0) {
blocks = (clampInt(currentVal, 0, maxVal) * barLen) / maxVal;}
cout << "[";
for (int pos = 0; pos < barLen; pos++) {
cout << ((pos < blocks) ? "#" : ".");}
cout << "] " << currentVal << "/" << maxVal;}
void drawRoomBox(int fl, int rm, int pFloor, int pRoom) {
if (fl == pFloor && rm == pRoom) {
cout << "[>F" << fl << "-R" << rm << "<]";
} else {
cout << "[ F" << fl << "-R" << rm << " ]";}
}
void drawTaskStatus(bool isDone, const char* desc) {
cout << (isDone ? " [X] " : " [ ] ") << desc << endl;}
void renderDashboard(int playerFloor, int playerRoom, int energy, int time, int score,
const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
int emergencyTripsLeft) {
printHeader("STATUS");
cout << "Location : F" << playerFloor << "-R" << playerRoom
<< " (" << lookupRoomTitle(playerFloor, playerRoom) << ")" << endl;
cout << "Energy   : ";
drawProgressBar(energy, MAX_ENERGY);
cout << endl;
cout << "Time     : ";
drawProgressBar(time, MAX_TIME);
cout << endl;
cout << "Score    : " << score << " / 520" << endl;
cout << "Lift 2 emergency trips : " << emergencyTripsLeft << endl;
cout << "Inventory: ";
if (inventoryCount <= 0) {
cout << "Empty";
} else {
for (int slot = 0; slot < inventoryCount; slot++) {
if (slot > 0) {
cout << ", ";
}
cout << getEntityName(inventory[slot]);}
}
cout << endl;}
void renderRoomDetails(int floor, int room,
const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
int entityCount) {
if (floor < 1 || floor > NUM_FLOORS || room < 1 || room > ROOMS_PER_FLOOR) {
return;}
cout << "Room: F" << floor << "-R" << room << " - " << lookupRoomTitle(floor, room) << endl;
if (entityCount <= 0) {
cout << "Nothing here." << endl;
return;
}
for (int idx = 0; idx < entityCount; idx++) {
char itemSym = roomEntities[floor - 1][room - 1][idx];
cout << "  [" << itemSym << "] " << getEntityName(itemSym) << endl;}
}
void renderAsciiBuilding(int playerFloor, int playerRoom) {
const char* floorLinks[NUM_FLOORS][ROOMS_PER_FLOOR - 1] = {
{"--W--", "[L1]-", "--D--"},
{"--D--", "[L1]-", "--D--"},
{"--L--", "--W--", "--D--"},
{"--W--", " ### ", "--D--"},
{"--D--", "--D--", "--W--"}};
const char* transitTags[NUM_FLOORS] = {
"   S1 (R1)  L1 (R2/R3)",
"   S1 S2 (R1)  L1 (R2/R3)  L2 (R4)",
"   S2 (R1)",
"   S3 (R1)  L2 (R4)",
"   S3 (R1)  L2 (R4)"};
cout << "BUILDING MAP" << endl << endl;
for (int fl = NUM_FLOORS; fl >= 1; fl--) {
for (int rm = 1; rm <= ROOMS_PER_FLOOR; rm++) {
drawRoomBox(fl, rm, playerFloor, playerRoom);
if (rm < ROOMS_PER_FLOOR) {
cout << floorLinks[fl - 1][rm - 1];}
}
cout << transitTags[fl - 1] << endl;}
cout << "Legend: [>Fx-Rx<] = You, D = Door, W = Window, L = Locked, ### = Wall" << endl;
cout << "        S1-S3 = Stairs, L1/L2 = Lifts" << endl;}
void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES]) {
const char* taskText[OBJ_MISSION_WON] = {
"Collect the Master Key (F1-R2)",
"Find clue digit 4 (F3-R2)",
"Find clue digit 2 (F4-R3)",
"Find clue digit 7 (F5-R1)",
"Unlock the cabinet with the code (F5-R1)",
"Get the Train Key (F5-R1)",
"Collect the Fuse (F3-R2)",
"Install the Fuse at the Control Panel (F3-R4)",
"Collect the Lift Pass (F3-R4)",
"Restore Lift 2",
"Rescue the passenger (F4-R1)",
"Collect the Cat Carrier (F5-R3)",
"Secure the cat (F3-R3)",
"Prepare and board the train (F5-R2)"};
printHeader("OBJECTIVES");
int doneCount = 0;
for (int idx = 0; idx < OBJ_MISSION_WON; idx++) {
drawTaskStatus(objectives[idx], taskText[idx]);
if (objectives[idx]) {
doneCount++;}
}
cout << "Progress: " << doneCount << " / " << OBJ_MISSION_WON << endl;
}