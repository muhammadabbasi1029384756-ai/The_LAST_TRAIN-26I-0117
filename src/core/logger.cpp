#include "logger.h"
#include "util.h"
#include "state.h"
#include "physics.h"
#include "level.h"
#include <iostream>
#include <fstream>
#include <cstring>
#include <cstdlib>
#include <cstdio>
using namespace std;
const char* const OBJECTIVE_KEYS[NUM_OBJECTIVES] = {
    "MASTER_KEY",     "CLUE_4",         "CLUE_2",      "CLUE_7",        "CABINET",   "TRAIN_KEY",
    "FUSE_COLLECTED", "FUSE_INSTALLED", "LIFT_PASS",   "LIFT2_ACTIVE",  "PASSENGER", "CAT_CARRIER",
    "CAT_SECURED",    "TRAIN_PREPARED", "MISSION_WON", "MISSION_FAILED"};

const char* const OBJECTIVE_NAMES[OBJ_MISSION_WON] = {
    "Master Key collected", "Clue digit 4 found",      "Clue digit 2 found",
    "Clue digit 7 found",   "Cabinet unlocked (427)",  "Train Key acquired",
    "Fuse collected",       "Fuse installed at panel", "Lift Pass collected",
    "Lift 2 restored",      "Passenger rescued",       "Cat Carrier collected",
    "Cat secured",          "Train prepared, boarded"};

const char* const OBJECTIVE_ROOMS[OBJ_MISSION_WON] = {"F1-R2", "F3-R2", "F4-R3", "F5-R1", "F5-R1",
                                                      "F5-R1", "F3-R2", "F3-R4", "F3-R4", "F2/4/5",
                                                      "F4-R1", "F5-R3", "F3-R3", "F5-R2"};

const int OBJECTIVE_POINTS[OBJ_MISSION_WON] = {SCORE_KEY_COLLECT,
                                               SCORE_CLUE_FOUND,
                                               SCORE_CLUE_FOUND,
                                               SCORE_CLUE_FOUND,
                                               SCORE_CABINET_UNLOCK,
                                               SCORE_TRAIN_KEY,
                                               0,
                                               SCORE_INSTALL_FUSE,
                                               SCORE_LIFT_PASS,
                                               0,
                                               SCORE_RESCUE_PASSENGER,
                                               0,
                                               SCORE_SECURE_CAT,
                                               SCORE_PREPARE_TRAIN};

const int REPORT_WIDTH = 66;

void resetLoadedState(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES],
                      char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                      int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    inventoryCount = 0;
    for (int idx = 0; idx < MAX_INVENTORY_CAPACITY; idx++) {
        inventory[idx] = ENT_NONE;
    }
    for (int idx = 0; idx < NUM_OBJECTIVES; idx++) {
        objectives[idx] = false;
    }
    for (int fl = 0; fl < NUM_FLOORS; fl++) {
        for (int rm = 0; rm < ROOMS_PER_FLOOR; rm++) {
            entityCounts[fl][rm] = 0;
            for (int slot = 0; slot < MAX_ENTITIES_PER_ROOM; slot++) {
                roomEntities[fl][rm][slot] = ENT_NONE;
            }
        }
    }
}

// Writes symbols separated by spaces, or NONE when the list is empty.
void writeSymbolList(ofstream& outFile, const char* symbols, int count) {
    if (count <= 0) {
        outFile << "NONE";
        return;
    }
    for (int idx = 0; idx < count; idx++) {
        if (idx > 0) {
            outFile << ' ';
        }
        outFile << symbols[idx];
    }
}


bool saveGameStateToFile(const char* filename, int playerFloor, int playerRoom, int energy, int time,
                         int score, const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                         const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft,
                         const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    ofstream outFile(filename);
    if (!outFile) {
        return false;
    }
    char text[MAX_LINE_LEN];
    outFile << "# ==========================================" << endl;
    outFile << "#  THE LAST TRAIN - SAVED GAME STATE" << endl;
    outFile << "#  Lines starting with # are ignored." << endl;
    outFile << "# ==========================================" << endl;
    outFile << endl;

    outFile << "[PLAYER]" << endl;
    snprintf(text, MAX_LINE_LEN, "LOCATION        = F%d-R%d", playerFloor, playerRoom);
    outFile << text << endl;
    snprintf(text, MAX_LINE_LEN, "ENERGY          = %d", energy);
    outFile << text << endl;
    snprintf(text, MAX_LINE_LEN, "TIME            = %d", time);
    outFile << text << endl;
    snprintf(text, MAX_LINE_LEN, "SCORE           = %d", score);
    outFile << text << endl;
    snprintf(text, MAX_LINE_LEN, "EMERGENCY_TRIPS = %d", emergencyTripsLeft);
    outFile << text << endl;
    outFile << endl;

    outFile << "[INVENTORY]" << endl;
    outFile << "COUNT = " << inventoryCount << endl;
    outFile << "ITEMS = ";
    writeSymbolList(outFile, inventory, inventoryCount);
    outFile << endl;
    for (int idx = 0; idx < inventoryCount; idx++) {
        outFile << "#   " << inventory[idx] << "  " << getEntityName(inventory[idx]) << endl;
    }
    outFile << endl;

    outFile << "[OBJECTIVES]" << endl;
    for (int idx = 0; idx < NUM_OBJECTIVES; idx++) {
        snprintf(text, MAX_LINE_LEN, "%-15s = %s", OBJECTIVE_KEYS[idx], objectives[idx] ? "YES" : "NO");
        outFile << text << endl;
    }
    outFile << endl;

    outFile << "[ROOMS]" << endl;
    for (int fl = 0; fl < NUM_FLOORS; fl++) {
        for (int rm = 0; rm < ROOMS_PER_FLOOR; rm++) {
            outFile << "F" << (fl + 1) << "-R" << (rm + 1) << " = ";
            writeSymbolList(outFile, roomEntities[fl][rm], entityCounts[fl][rm]);
            outFile << endl;
        }
    }
    outFile.close();
    return true;
}

int findObjectiveIndex(const char* key) {
    for (int idx = 0; idx < NUM_OBJECTIVES; idx++) {
        if (stringEquals(key, OBJECTIVE_KEYS[idx])) {
            return idx;
        }
    }
    return -1;
}

bool loadGameStateFromFile(const char* filename, int& playerFloor, int& playerRoom, int& energy, int& time,
                           int& score, char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                           bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                           char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                           int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    ifstream inFile(filename);
    if (!inFile) {
        return false;
    }
   
    char tmpInventory[MAX_INVENTORY_CAPACITY];
    int tmpInventoryCount = 0;
    bool tmpObjectives[NUM_OBJECTIVES];
    char tmpEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
    int tmpCounts[NUM_FLOORS][ROOMS_PER_FLOOR];
    resetLoadedState(tmpInventory, tmpInventoryCount, tmpObjectives, tmpEntities, tmpCounts);
    int tmpFloor = 0;
    int tmpRoom = 0;
    int tmpEnergy = energy;
    int tmpTime = time;
    int tmpScore = score;
    int tmpTrips = 0;
    bool hasLocation = false;
    int objectivesRead = 0;

    char buf[MAX_LINE_LEN];
    while (inFile.getline(buf, MAX_LINE_LEN)) {
        trimWhitespace(buf);
        if (buf[0] == '\0' || buf[0] == '#' || buf[0] == '[') {
            continue;
        }
        char* sep = strchr(buf, '=');
        if (sep == nullptr) {
            continue;
        }
        *sep = '\0';
        char* valStr = sep + 1;
        trimWhitespace(buf);
        trimWhitespace(valStr);

        int pickF = 0;
        int pickR = 0;
        int objIdx = findObjectiveIndex(buf);
        if (stringEquals(buf, "LOCATION")) {
            if (sscanf(valStr, "F%d-R%d", &pickF, &pickR) != 2 || pickF < 1 || pickF > NUM_FLOORS ||
                pickR < 1 || pickR > ROOMS_PER_FLOOR) {
                inFile.close();
                return false;
            }
            tmpFloor = pickF;
            tmpRoom = pickR;
            hasLocation = true;
        } else if (stringEquals(buf, "ENERGY")) {
            tmpEnergy = clampInt(atoi(valStr), 0, MAX_ENERGY);
        } else if (stringEquals(buf, "TIME")) {
            tmpTime = clampInt(atoi(valStr), 0, MAX_TIME);
        } else if (stringEquals(buf, "SCORE")) {
            tmpScore = clampInt(atoi(valStr), 0, MAX_SCORE);
        } else if (stringEquals(buf, "EMERGENCY_TRIPS")) {
            tmpTrips = clampInt(atoi(valStr), 0, EMERGENCY_TRIP_LIMIT);
        } else if (stringEquals(buf, "ITEMS")) {
            if (!stringEquals(valStr, "NONE")) {
                for (int idx = 0; valStr[idx] != '\0'; idx++) {
                    if (valStr[idx] != ' ') {
                        addItem(tmpInventory, tmpInventoryCount, valStr[idx]);
                    }
                }
            }
        } else if (objIdx >= 0) {
            tmpObjectives[objIdx] = stringEquals(valStr, "YES");
            objectivesRead++;
        } else if (sscanf(buf, "F%d-R%d", &pickF, &pickR) == 2) {
            if (pickF >= 1 && pickF <= NUM_FLOORS && pickR >= 1 && pickR <= ROOMS_PER_FLOOR &&
                !stringEquals(valStr, "NONE")) {
                for (int idx = 0; valStr[idx] != '\0'; idx++) {
                    int pos = tmpCounts[pickF - 1][pickR - 1];
                    if (valStr[idx] != ' ' && pos < MAX_ENTITIES_PER_ROOM) {
                        tmpEntities[pickF - 1][pickR - 1][pos] = valStr[idx];
                        tmpCounts[pickF - 1][pickR - 1] = pos + 1;
                    }
                }
            }
        }
    }
    inFile.close();
    if (!hasLocation || objectivesRead != NUM_OBJECTIVES) {
        return false;
    }

    playerFloor = tmpFloor;
    playerRoom = tmpRoom;
    energy = tmpEnergy;
    time = tmpTime;
    score = tmpScore;
    emergencyTripsLeft = tmpTrips;
    inventoryCount = tmpInventoryCount;
    for (int idx = 0; idx < MAX_INVENTORY_CAPACITY; idx++) {
        inventory[idx] = tmpInventory[idx];
    }
    for (int idx = 0; idx < NUM_OBJECTIVES; idx++) {
        objectives[idx] = tmpObjectives[idx];
    }
    for (int fl = 0; fl < NUM_FLOORS; fl++) {
        for (int rm = 0; rm < ROOMS_PER_FLOOR; rm++) {
            entityCounts[fl][rm] = tmpCounts[fl][rm];
            for (int slot = 0; slot < MAX_ENTITIES_PER_ROOM; slot++) {
                roomEntities[fl][rm][slot] = tmpEntities[fl][rm][slot];
            }
        }
    }
    return true;
}


void writeReportRule(ofstream& out, char fill) {
    out << '+';
    for (int idx = 0; idx < REPORT_WIDTH + 2; idx++) {
        out << fill;
    }
    out << '+' << endl;
}

void writeReportRow(ofstream& out, const char* text) {
    char padded[MAX_LINE_LEN];
    snprintf(padded, MAX_LINE_LEN, "| %-*s |", REPORT_WIDTH, text);
    out << padded << endl;
}

void writeReportBar(ofstream& out, const char* label, int value, int maxValue) {
    const int barLen = 30;
    char bar[barLen + 1];
    int filled = (maxValue > 0) ? (clampInt(value, 0, maxValue) * barLen) / maxValue : 0;
    for (int idx = 0; idx < barLen; idx++) {
        bar[idx] = (idx < filled) ? '#' : '.';
    }
    bar[barLen] = '\0';
    char line[MAX_LINE_LEN];
    snprintf(line, MAX_LINE_LEN, "  %-8s [%s]  %3d / %d", label, bar, value, maxValue);
    writeReportRow(out, line);
}

void writeGameSummaryReport(const char* filename, int score, int remainingEnergy, int remainingTime,
                            const bool objectives[NUM_OBJECTIVES], bool victory, int commandsIssued,
                            int commandsRejected) {
    ofstream reportOut(filename);
    if (!reportOut) {
        cout << "Could not write summary to " << filename << endl;
        return;
    }
    const char* reasonText = "Player quit before finishing.";
    if (victory) {
        reasonText = "Mission completed.";
    } else if (remainingEnergy <= 0) {
        reasonText = "Energy depleted.";
    } else if (remainingTime <= 0) {
        reasonText = "Time depleted.";
    }
    char line[MAX_LINE_LEN];

    writeReportRule(reportOut, '=');
    writeReportRow(reportOut, "             THE LAST TRAIN  -  FINAL SESSION REPORT");
    writeReportRule(reportOut, '=');
    snprintf(line, MAX_LINE_LEN, "  Outcome : %s", victory ? "VICTORY" : "DEFEAT");
    writeReportRow(reportOut, line);
    snprintf(line, MAX_LINE_LEN, "  Reason  : %s", reasonText);
    writeReportRow(reportOut, line);

    writeReportRule(reportOut, '-');
    writeReportRow(reportOut, "RESOURCES");
    writeReportBar(reportOut, "Score", score, MAX_SCORE);
    writeReportBar(reportOut, "Energy", remainingEnergy, MAX_ENERGY);
    writeReportBar(reportOut, "Time", remainingTime, MAX_TIME);

    writeReportRule(reportOut, '-');
    snprintf(line, MAX_LINE_LEN, "%-34s%-9s%-13s%10s", "OBJECTIVES", "ROOM", "STATUS", "POINTS");
    writeReportRow(reportOut, line);
    int doneCount = 0;
    int earned = 0;
    for (int idx = 0; idx < OBJ_MISSION_WON; idx++) {
        char points[16] = "";
        if (OBJECTIVE_POINTS[idx] > 0) {
            snprintf(points, sizeof(points), objectives[idx] ? "+%d" : "(%d)", OBJECTIVE_POINTS[idx]);
        }
        if (objectives[idx]) {
            doneCount++;
            earned += OBJECTIVE_POINTS[idx];
        }
        snprintf(line, MAX_LINE_LEN, "  %-32s%-9s%-13s%10s", OBJECTIVE_NAMES[idx], OBJECTIVE_ROOMS[idx],
                 objectives[idx] ? "[X] done" : "[ ] missing", points);
        writeReportRow(reportOut, line);
    }
    char bonus[16];
    snprintf(bonus, sizeof(bonus), victory ? "+%d" : "(%d)", SCORE_MISSION_VICTORY);
    if (victory) {
        earned += SCORE_MISSION_VICTORY;
    }
    snprintf(line, MAX_LINE_LEN, "  %-32s%-9s%-13s%10s", "Full mission victory bonus", "-",
             victory ? "[X] done" : "[ ] missing", bonus);
    writeReportRow(reportOut, line);
    snprintf(line, MAX_LINE_LEN, "%56s%10d", "TOTAL SCORE", earned);
    writeReportRow(reportOut, line);

    writeReportRule(reportOut, '-');
    writeReportRow(reportOut, "SESSION AUDIT");
    snprintf(line, MAX_LINE_LEN, "  Objectives completed : %d / %d", doneCount, OBJ_MISSION_WON);
    writeReportRow(reportOut, line);
    snprintf(line, MAX_LINE_LEN, "  Commands issued      : %d", commandsIssued);
    writeReportRow(reportOut, line);
    snprintf(line, MAX_LINE_LEN, "  Commands accepted    : %d", commandsIssued - commandsRejected);
    writeReportRow(reportOut, line);
    snprintf(line, MAX_LINE_LEN, "  Commands rejected    : %d", commandsRejected);
    writeReportRow(reportOut, line);
    writeReportRule(reportOut, '=');
    reportOut.close();
}
