#include "level.h"
#include "util.h"
#include "physics.h"
#include <fstream>
#include <cstring>
#include <cstdlib>
using namespace std;
bool isKnownEntity(char sym) {
switch (sym) {
case ENT_MASTER_KEY:
case ENT_ENERGY_PACK:
case ENT_EMERGENCY_TOOLKIT:
case ENT_CLUE_4:
case ENT_FUSE:
case ENT_CAT:
case ENT_CONTROL_PANEL:
case ENT_LIFT_PASS:
case ENT_PASSENGER:
case ENT_MEDICAL_KIT:
case ENT_EMERGENCY_CARD:
case ENT_CLUE_2:
case ENT_CLUE_7:
case ENT_CABINET_TRAIN_KEY:
case ENT_CAT_CARRIER:
case ENT_OBSERVATION_TOKEN:
return true;
default:
return false;}
}
bool loadBuildingMap(const char* filename,
char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
ifstream mapIn(filename);
if (!mapIn) {
return false;}
for (int fl = 0; fl < NUM_FLOORS; fl++) {
for (int gap = 0; gap < ROOMS_PER_FLOOR - 1; gap++) {
horizontalConn[fl][gap] = CONN_NONE;}
for (int rm = 0; rm < ROOMS_PER_FLOOR; rm++) {
entityCounts[fl][rm] = 0;
for (int slot = 0; slot < MAX_ENTITIES_PER_ROOM; slot++) {
roomEntities[fl][rm][slot] = ENT_NONE;}
}
}
char rowText[MAX_LINE_LEN];
int parsedFloors = 0;
while (parsedFloors < NUM_FLOORS && mapIn.getline(rowText, MAX_LINE_LEN)) {
char* firstTag = strstr(rowText, "-R1");
if (firstTag == nullptr || (firstTag - rowText) < 2) {
continue;}
int floorNum = *(firstTag - 1) - '0';
if (floorNum < 1 || floorNum > NUM_FLOORS) {
continue;}
int colPos[ROOMS_PER_FLOOR];
colPos[0] = (int)((firstTag - 2) - rowText);
int foundRooms = 1;
for (char* scan = firstTag + 1; *scan != '\0' && foundRooms < ROOMS_PER_FLOOR; scan++) {
if (*scan == 'F' && *(scan + 1) == ('0' + floorNum) && *(scan + 2) == '-') {
colPos[foundRooms] = (int)(scan - rowText);
int prevCol = colPos[foundRooms - 1] + 5;
int currCol = colPos[foundRooms];
for (int c = prevCol; c < currCol; c++) {
char ch = rowText[c];
if (ch == 'L' && (c + 1 < currCol) && rowText[c + 1] == '1') {
c++;
continue;}
if (ch == CONN_DOOR || ch == CONN_WINDOW || ch == CONN_LOCKED_DOOR || ch == CONN_SOLID_WALL) {
horizontalConn[floorNum - 1][foundRooms - 1] = ch;
break;}
}
foundRooms++;}
}
if (mapIn.getline(rowText, MAX_LINE_LEN)) {
int rowLen = (int)strlen(rowText);
for (int rm = 0; rm < foundRooms; rm++) {
int lo = (colPos[rm] > 0) ? (colPos[rm] - 1) : 0;
int hi = colPos[rm] + 9;
if (hi >= rowLen) {
hi = rowLen - 1;
}
for (int idx = lo; idx <= hi; idx++) {
char itemChar = rowText[idx];
if (isKnownEntity(itemChar) && entityCounts[floorNum - 1][rm] < MAX_ENTITIES_PER_ROOM) {
int count = entityCounts[floorNum - 1][rm];
roomEntities[floorNum - 1][rm][count] = itemChar;
entityCounts[floorNum - 1][rm] = count + 1;}
}
}
}
parsedFloors++;
}
mapIn.close();
return (parsedFloors == NUM_FLOORS);
}
bool loadInitialState(const char* filename,
int& playerFloor, int& playerRoom,
int& energy, int& time, int& score,
char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft) {
ifstream stateIn(filename);
if (!stateIn) {
return false;}
playerFloor = 1;
playerRoom = 1;
energy = INITIAL_ENERGY;
time = INITIAL_TIME;
score = INITIAL_SCORE;
inventoryCount = 0;
emergencyTripsLeft = 0;
for (int idx = 0; idx < MAX_INVENTORY_CAPACITY; idx++) {
inventory[idx] = ENT_NONE;}
for (int idx = 0; idx < NUM_OBJECTIVES; idx++) {
objectives[idx] = false;}
char lineBuf[MAX_LINE_LEN];
while (stateIn.getline(lineBuf, MAX_LINE_LEN)) {
char* sep = strchr(lineBuf, ':');
if (sep == nullptr) {
continue;}
*sep = '\0';
char* valStr = sep + 1;
trimWhitespace(lineBuf);
trimWhitespace(valStr);
if (stringEquals(lineBuf, "INITIAL_ENERGY") || stringEquals(lineBuf, "ENERGY")) {
energy = clampInt(atoi(valStr), 0, MAX_ENERGY);
} else if (stringEquals(lineBuf, "INITIAL_TIME") || stringEquals(lineBuf, "TIME")) {
time = clampInt(atoi(valStr), 0, MAX_TIME);
} else if (stringEquals(lineBuf, "INITIAL_SCORE") || stringEquals(lineBuf, "SCORE")) {
int parsed = atoi(valStr);
score = (parsed < 0) ? 0 : parsed;
} else if (stringEquals(lineBuf, "PLAYER_FLOOR") || stringEquals(lineBuf, "START_FLOOR")) {
playerFloor = clampInt(atoi(valStr), 1, NUM_FLOORS);
} else if (stringEquals(lineBuf, "PLAYER_ROOM") || stringEquals(lineBuf, "START_ROOM")) {
playerRoom = clampInt(atoi(valStr), 1, ROOMS_PER_FLOOR);}
}
stateIn.close();
return true;}
bool validateStartingRoom(int startFloor, int startRoom,
const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]) {
if (startFloor < 1 || startFloor > NUM_FLOORS || startRoom < 1 || startRoom > ROOMS_PER_FLOOR) {
return false;}
bool seen[NUM_FLOORS][ROOMS_PER_FLOOR];
for (int fl = 0; fl < NUM_FLOORS; fl++) {
for (int rm = 0; rm < ROOMS_PER_FLOOR; rm++) {
seen[fl][rm] = false;}
}
int bfsF[TOTAL_ROOMS];
int bfsR[TOTAL_ROOMS];
int head = 0;
int tail = 0;
bfsF[tail] = startFloor;
bfsR[tail] = startRoom;
tail++;
seen[startFloor - 1][startRoom - 1] = true;
while (head < tail) {
int curF = bfsF[head];
int curR = bfsR[head];
head++;
for (int nxtF = 1; nxtF <= NUM_FLOORS; nxtF++) {
for (int nxtR = 1; nxtR <= ROOMS_PER_FLOOR; nxtR++) {
if (!seen[nxtF - 1][nxtR - 1]) {
char linkType = CONN_NONE;
if (isDirectlyConnected(curF, curR, nxtF, nxtR, horizontalConn, linkType)) {
seen[nxtF - 1][nxtR - 1] = true;
bfsF[tail] = nxtF;
bfsR[tail] = nxtR;
tail++;}
}
}
}
}
return seen[4][1];}
const char* getEntityName(char entitySymbol) {
switch (entitySymbol) {
case ENT_MASTER_KEY: return "Master Key";
case ENT_ENERGY_PACK: return "Energy Pack";
case ENT_EMERGENCY_TOOLKIT: return "Emergency Toolkit";
case ENT_CLUE_4: return "Clue Digit 4";
case ENT_FUSE: return "Fuse";
case ENT_CAT: return "Cat";
case ENT_CONTROL_PANEL: return "Control Panel";
case ENT_LIFT_PASS: return "Lift Pass";
case ENT_PASSENGER: return "Injured Passenger";
case ENT_MEDICAL_KIT: return "Medical Kit";
case ENT_EMERGENCY_CARD: return "Emergency Access Card";
case ENT_CLUE_2: return "Clue Digit 2";
case ENT_CLUE_7: return "Clue Digit 7";
case ENT_CABINET_TRAIN_KEY: return "Cabinet / Train Key";
case ENT_CAT_CARRIER: return "Cat Carrier";
case ENT_OBSERVATION_TOKEN: return "Observation Token";
default: return "Unknown";
}}