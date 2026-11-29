#include "viewer_iface.h"
#include "level.h"
#include "util.h"
#include <fstream>
#include <iostream>
using namespace std;

void renderDashboard(int playerFloor, int playerRoom, int energy, int time, int score, const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, int emergencyTripsLeft) {
    printHeader("STATUS");

    const char* currentRoomTitle = getRoomName(playerFloor, playerRoom);
    cout << "Location : F" << playerFloor << "-R" << playerRoom << " (" << currentRoomTitle << ")" << endl;
    cout << "Energy   : " << energy << " / " << MAX_ENERGY << endl;
    cout << "Time     : " << time << " / " << MAX_TIME << endl;
    cout << "Score    : " << score << endl;
    cout << "Lift2 emergency trips left: " << emergencyTripsLeft << endl;
    cout << "Inventory (" << inventoryCount << "/" << MAX_INVENTORY_CAPACITY << "): ";
    if (inventoryCount == 0) {
        cout << "empty";
    } 
    else {
        const char* bagPtr = inventory;
        for (int i = 0; i < inventoryCount; i++) {
            char itemSymbol = *(bagPtr + i);
            cout << "[" << itemSymbol << " " << getEntityName(itemSymbol) << "] ";
        }
    }
    cout << endl;
}
void renderRoomDetails(int floor, int room, const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int entityCount) {
    const char* roomTitle = getRoomName(floor, room);
    cout << "Room F" << floor << "-R" << room << " (" << roomTitle << ") contains:\n";

    if (entityCount == 0) {
        cout << "  (nothing)\n";
    }
    else {
        const char* roomItems = roomEntities[floor - 1][room - 1];
        for (int i = 0; i != entityCount; i++) {
            char itemSymbol = *(roomItems + i);
            cout << "  " << itemSymbol << "  " << getEntityName(itemSymbol) << endl;
        }
    }
}
void renderAsciiBuilding(int playerFloor, int playerRoom) {
    ifstream fin("data/building.txt");
    if (!fin.is_open()) {
        cout << "(building.txt not found)\n";
        return;
    }
    printHeader("BUILDING (* marks you)");

    char mapLine[MAX_LINE_LEN];
    int printedLines = 0;

    while (fin.getline(mapLine, MAX_LINE_LEN)) {
        int lineLength = 0;
        bool hasVisibleText = false;
        for (int i = 0; mapLine[i] != '\0'; i++) {
            if (mapLine[i] == '\r') {
                mapLine[i] = '\0';
                break;
            }
            if (mapLine[i] != ' ' && mapLine[i] != '\t' && mapLine[i] != '\n') {
                hasVisibleText = true;
            }
            lineLength++;
        }

        if (!hasVisibleText && printedLines > 5) {
            break;
        }
        int labelCol = findLabel(mapLine, playerFloor, playerRoom);
        if (labelCol > 0 && labelCol + 5 < lineLength) {
            mapLine[labelCol - 1] = '*';
            mapLine[labelCol + 5] = '*';
        }
        cout << mapLine << endl;
        printedLines++;
    }
}
void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES]) {
    const char* objectiveTitles[NUM_OBJECTIVES] = {
        "Master Key collected",
        "Clue 4 found",
        "Clue 2 found",
        "Clue 7 found",
        "Cabinet unlocked",
        "Train Key collected",
        "Fuse collected",
        "Fuse installed",
        "Lift Pass collected",
        "Lift 2 active",
        "Passenger rescued",
        "Cat Carrier collected",
        "Cat secured",
        "Train prepared",
        "Mission WON",
        "Mission FAILED"
    };
    printHeader("OBJECTIVES");

    const bool* statusPtr = objectives;
    const char** titlePtr = objectiveTitles;

    int i = 0;
    while (i != NUM_OBJECTIVES) {
        const char* checkBox = *(statusPtr + i) ? "[x] " : "[ ] ";
        cout << checkBox << *(titlePtr + i) << endl;
        i++;
    }
}
