#include "viewer_iface.h"
#include "util.h"
#include "level.h"
#include "physics.h"
#include "switches.h"
#include <iostream>
#include <iomanip>
#include <cstring>
#include <cstdio>
using namespace std;
const int LEGEND_WIDTH = 78;
void renderMapLegend();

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
    default: return "Unknown";
    }
}

void drawProgressBar(int currentVal, int maxVal) {
    int barLen = 20;
    int blocks = 0;
    if (maxVal > 0) {
        blocks = (clampInt(currentVal, 0, maxVal) * barLen) / maxVal;
    }
    cout << "[";
    for (int pos = 0; pos < barLen; pos++) {
        cout << ((pos < blocks) ? "#" : ".");
    }
    cout << "] " << currentVal << "/" << maxVal;
}

void drawRoomBox(int fl, int rm, int pFloor, int pRoom) {
    if (fl == pFloor && rm == pRoom) {
        cout << "[>F" << fl << "-R" << rm << "<]";
    } else {
        cout << "[ F" << fl << "-R" << rm << " ]";
    }
}

void drawTaskStatus(bool isDone, const char* desc) {
    cout << (isDone ? " [X] " : " [ ] ") << desc << endl;
}

void renderDashboard(int playerFloor, int playerRoom, int energy, int time, int score,
                     const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                     int emergencyTripsLeft) {
    printHeader("STATUS");
    cout << "Location : F" << playerFloor << "-R" << playerRoom << " ("
         << lookupRoomTitle(playerFloor, playerRoom) << ")" << endl;
    cout << "Energy   : ";
    drawProgressBar(energy, MAX_ENERGY);
    cout << endl;
    cout << "Time     : ";
    drawProgressBar(time, MAX_TIME);
    cout << endl;
    cout << "Score    : " << score << " / " << MAX_SCORE << endl;
    cout << "Lift 2 emergency trips : " << emergencyTripsLeft << endl;
    cout << "Inventory: ";
    if (inventoryCount <= 0) {
        cout << "Empty";
    } else {
        for (int slot = 0; slot < inventoryCount; slot++) {
            if (slot > 0) {
                cout << ", ";
            }
            cout << getEntityName(inventory[slot]);
        }
    }
    cout << endl;
}

void renderRoomDetails(int floor, int room,
                       const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       int entityCount) {
    if (floor < 1 || floor > NUM_FLOORS || room < 1 || room > ROOMS_PER_FLOOR) {
        return;
    }
    cout << "Room: F" << floor << "-R" << room << " - " << lookupRoomTitle(floor, room) << endl;
    if (entityCount <= 0) {
        cout << "Nothing here." << endl;
        return;
    }
    for (int idx = 0; idx < entityCount; idx++) {
        char itemSym = roomEntities[floor - 1][room - 1][idx];
        cout << "  [" << itemSym << "] " << getEntityName(itemSym) << endl;
    }
}


const int MAP_ROWS = NUM_FLOORS * 5 + 1;
const int MAP_COLS = 108;
const int FLOOR_HEIGHT = 5;
const int LEFT_WALL_COL = 15;
const int RIGHT_WALL_COL = 92;
const int STAIR_COL = 12;
const int SHAFT_LEFT_COL = 49;
const int SHAFT_RIGHT_COL = 58;
const int SHAFT_LINK_COL = 53;
const int UPPER_MID_WALL_COL = 54;
const int LIFT2_BOX_COL = 96;
const int LIFT2_LINK_COL = 100;

int floorTopRow(int fl) {
    return (NUM_FLOORS - fl) * FLOOR_HEIGHT;
}

bool hasLift1Shaft(int fl) {
    return canUseLift1(fl, (fl == 1) ? 2 : 1);
}

void putText(char canvas[MAP_ROWS][MAP_COLS + 1], int row, int col, const char* text) {
    if (row < 0 || row >= MAP_ROWS || text == nullptr) {
        return;
    }
    for (int idx = 0; text[idx] != '\0'; idx++) {
        int c = col + idx;
        if (c >= 0 && c < MAP_COLS) {
            canvas[row][c] = text[idx];
        }
    }
}

void putCentered(char canvas[MAP_ROWS][MAP_COLS + 1], int row, int centerCol, const char* text) {
    int len = (int)strlen(text);
    putText(canvas, row, centerCol - len / 2, text);
}

void getRoomWalls(int fl, int rm, int& leftCol, int& rightCol) {
    const int lowerLeft[ROOMS_PER_FLOOR] = {LEFT_WALL_COL, 32, SHAFT_RIGHT_COL, 75};
    const int lowerRight[ROOMS_PER_FLOOR] = {32, SHAFT_LEFT_COL, 75, RIGHT_WALL_COL};
    const int upperLeft[ROOMS_PER_FLOOR] = {LEFT_WALL_COL, 32, UPPER_MID_WALL_COL, 75};
    const int upperRight[ROOMS_PER_FLOOR] = {32, UPPER_MID_WALL_COL, 75, RIGHT_WALL_COL};
    if (hasLift1Shaft(fl)) {
        leftCol = lowerLeft[rm - 1];
        rightCol = lowerRight[rm - 1];
    } else {
        leftCol = upperLeft[rm - 1];
        rightCol = upperRight[rm - 1];
    }
}

const char* connectorLabel(char connType) {
    switch (connType) {
    case CONN_DOOR: return "[Door]";
    case CONN_WINDOW: return "[Window]";
    case CONN_LOCKED_DOOR: return "[Locked]";
    case CONN_SOLID_WALL: return "[Wall]";
    default: return nullptr;
    }
}

void drawFloor(char canvas[MAP_ROWS][MAP_COLS + 1], int fl,
               const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
               const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
               const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR], int playerFloor, int playerRoom) {
    int top = floorTopRow(fl);
    for (int c = LEFT_WALL_COL; c <= RIGHT_WALL_COL; c++) {
        canvas[top][c] = '-';
    }
    char text[MAX_NAME_LEN];
    for (int rm = 1; rm <= ROOMS_PER_FLOOR; rm++) {
        int leftCol = 0;
        int rightCol = 0;
        getRoomWalls(fl, rm, leftCol, rightCol);
        for (int r = 1; r < FLOOR_HEIGHT; r++) {
            canvas[top + r][leftCol] = '|';
            canvas[top + r][rightCol] = '|';
        }
        snprintf(text, MAX_NAME_LEN, "Floor %d", fl);
        putText(canvas, top + 1, leftCol + 2, text);
        snprintf(text, MAX_NAME_LEN, "Room %d", rm);
        putText(canvas, top + 2, leftCol + 2, text);
        int center = (leftCol + rightCol) / 2;
        int count = entityCounts[fl - 1][rm - 1];
        int len = 0;
        for (int idx = 0; idx < count && len + 2 < MAX_NAME_LEN; idx++) {
            if (idx > 0) {
                text[len++] = ' ';
            }
            text[len++] = roomEntities[fl - 1][rm - 1][idx];
        }
        text[len] = '\0';
        putCentered(canvas, top + 3, center, text);
        if (fl == playerFloor && rm == playerRoom) {
            putCentered(canvas, top + 4, center, "* YOU *");
        }
    }
    for (int gap = 0; gap < ROOMS_PER_FLOOR - 1; gap++) {
        const char* label = connectorLabel(horizontalConn[fl - 1][gap]);
        if (label == nullptr) {
            continue;
        }
        int wallCol = 0;
        int unused = 0;
        getRoomWalls(fl, gap + 1, unused, wallCol);
        putCentered(canvas, top + 3, wallCol, label);
    }
    if (hasLift1Shaft(fl)) {
        putText(canvas, top + 1, SHAFT_LEFT_COL + 1, "+------+");
        putText(canvas, top + 2, SHAFT_LEFT_COL + 1, "|LIFT 1|");
        putText(canvas, top + 3, SHAFT_LEFT_COL + 1, "+------+");
    }
    if (isLift2Stop(fl)) {
        putText(canvas, top + 1, LIFT2_BOX_COL, "+--------+");
        putText(canvas, top + 2, LIFT2_BOX_COL, "| Lift 2 |");
        putText(canvas, top + 3, LIFT2_BOX_COL, "+--------+");
    }
}

void drawStaircase(char canvas[MAP_ROWS][MAP_COLS + 1], int lowerFloor, int number) {
    int upperRow = floorTopRow(lowerFloor + 1) + 3;
    int lowerRow = floorTopRow(lowerFloor) + 2;
    putText(canvas, upperRow, STAIR_COL, ".->");
    putText(canvas, lowerRow, STAIR_COL, "'->");
    for (int row = upperRow + 1; row < lowerRow; row++) {
        canvas[row][STAIR_COL] = '|';
    }
    char label[MAX_NAME_LEN];
    snprintf(label, MAX_NAME_LEN, "Staircase %d", number);
    putText(canvas, (upperRow + lowerRow) / 2, 0, label);
}

void drawLiftLinks(char canvas[MAP_ROWS][MAP_COLS + 1]) {
    for (int row = floorTopRow(2) + 4; row <= floorTopRow(1); row++) {
        canvas[row][SHAFT_LINK_COL] = '|';
    }
    int prevStop = 0;
    for (int fl = NUM_FLOORS; fl >= 1; fl--) {
        if (!isLift2Stop(fl)) {
            continue;
        }
        if (prevStop != 0) {
            char link = (prevStop - fl == 1) ? '|' : ':';
            for (int row = floorTopRow(prevStop) + 4; row <= floorTopRow(fl); row++) {
                canvas[row][LIFT2_LINK_COL] = link;
            }
        }
        prevStop = fl;
    }
}

void addWallJunctions(char canvas[MAP_ROWS][MAP_COLS + 1]) {
    for (int row = 0; row < MAP_ROWS; row += FLOOR_HEIGHT) {
        for (int c = LEFT_WALL_COL; c <= RIGHT_WALL_COL; c++) {
            bool wallAbove = (row > 0 && canvas[row - 1][c] == '|');
            bool wallBelow = (row + 1 < MAP_ROWS && canvas[row + 1][c] == '|');
            if (canvas[row][c] == '-' && (wallAbove || wallBelow)) {
                canvas[row][c] = '+';
            }
        }
    }
}

void renderAsciiBuilding(int playerFloor, int playerRoom,
                         const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                         const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    char canvas[MAP_ROWS][MAP_COLS + 1];
    for (int row = 0; row < MAP_ROWS; row++) {
        for (int c = 0; c < MAP_COLS; c++) {
            canvas[row][c] = ' ';
        }
        canvas[row][MAP_COLS] = '\0';
    }
    for (int fl = NUM_FLOORS; fl >= 1; fl--) {
        drawFloor(canvas, fl, horizontalConn, roomEntities, entityCounts, playerFloor, playerRoom);
    }
    for (int c = LEFT_WALL_COL; c <= RIGHT_WALL_COL; c++) {
        canvas[MAP_ROWS - 1][c] = '-';
    }
    addWallJunctions(canvas);
    int stairNumber = 0;
    for (int fl = 1; fl < NUM_FLOORS; fl++) {
        char linkType = CONN_NONE;
        if (isDirectlyConnected(fl, 1, fl + 1, 1, horizontalConn, linkType) && linkType == 'S') {
            stairNumber++;
            drawStaircase(canvas, fl, stairNumber);
        }
    }
    drawLiftLinks(canvas);
    printHeader("BUILDING MAP");
    for (int row = 0; row < MAP_ROWS; row++) {
        int last = MAP_COLS - 1;
        while (last >= 0 && canvas[row][last] == ' ') {
            last--;
        }
        canvas[row][last + 1] = '\0';
        cout << canvas[row] << endl;
    }
    renderMapLegend();
}

void printLegendRow(const char* text) {
    cout << "| " << left << setw(LEGEND_WIDTH) << text << " |" << right << endl;
}

void printLegendRule(const char* title) {
    cout << "+";
    int titleLen = (title == nullptr) ? 0 : (int)strlen(title) + 2;
    int dashes = LEGEND_WIDTH + 2 - titleLen;
    for (int idx = 0; idx < dashes / 2; idx++) {
        cout << "-";
    }
    if (titleLen > 0) {
        cout << " " << title << " ";
    }
    for (int idx = 0; idx < dashes - dashes / 2; idx++) {
        cout << "-";
    }
    cout << "+" << endl;
}

void renderMapLegend() {
    const char* passageSymbol[] = {"* YOU *", "[Door]",    "[Window]", "[Locked]",
                                   "[Wall]",  "Staircase", "LIFT 1",   "Lift 2"};
    const char* passageText[] = {"your current room",
                                 "ordinary door",
                                 "window",
                                 "locked door, needs Master Key (<)",
                                 "solid wall, no passage",
                                 "stairs between R1 rooms",
                                 "lift, F1 <-> F2 (R2/R3)",
                                 "lift, F2 / F4 / F5 (R4), skips F3"};
    const char* passageCost[] = {"", "-2E -1T", "-3E -2T", "-2E -1T", "", "-2E -1T", "-4E -3T", "-4E -3T"};
    const int passageCount = 8;
    const char itemSymbol[] = {ENT_MASTER_KEY,
                               ENT_ENERGY_PACK,
                               ENT_EMERGENCY_TOOLKIT,
                               ENT_CLUE_4,
                               ENT_FUSE,
                               ENT_CAT,
                               ENT_CONTROL_PANEL,
                               ENT_LIFT_PASS,
                               ENT_PASSENGER,
                               ENT_MEDICAL_KIT,
                               ENT_EMERGENCY_CARD,
                               ENT_CLUE_2,
                               ENT_CLUE_7,
                               ENT_CABINET_TRAIN_KEY,
                               ENT_CAT_CARRIER,
                               ENT_OBSERVATION_TOKEN};
    const int itemCount = 16;
    const int itemsPerRow = 3;
    char line[MAX_LINE_LEN];
    printLegendRule("LEGEND");
    snprintf(line, MAX_LINE_LEN, "%-68s%10s", "PASSAGES", "COST");
    printLegendRow(line);
    for (int idx = 0; idx < passageCount; idx++) {
        snprintf(line, MAX_LINE_LEN, "  %-12s%-54s%10s", passageSymbol[idx], passageText[idx],
                 passageCost[idx]);
        printLegendRow(line);
    }
    printLegendRule(nullptr);
    printLegendRow("ITEMS & ENTITIES");
    for (int idx = 0; idx < itemCount; idx += itemsPerRow) {
        int len = 0;
        for (int col = 0; col < itemsPerRow && idx + col < itemCount; col++) {
            char sym = itemSymbol[idx + col];
            len += snprintf(line + len, MAX_LINE_LEN - len, "  %c  %-21s", sym, getEntityName(sym));
        }
        printLegendRow(line);
    }
    printLegendRule(nullptr);
}

void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES]) {
    const char* taskText[OBJ_MISSION_WON] = {"Collect the Master Key (F1-R2)",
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
            doneCount++;
        }
    }
    cout << "Progress: " << doneCount << " / " << OBJ_MISSION_WON << endl;
}