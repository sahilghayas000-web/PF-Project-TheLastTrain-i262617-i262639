#include "logger.h"
#include "util.h"
#include <fstream>
#include <iostream>
using namespace std;

bool saveGameStateToFile(const char* filename, int playerFloor, int playerRoom, int energy, int time, int score, const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft, const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    ofstream saveFile(filename);
    if (!saveFile.is_open()) 
        return false;

    saveFile << "LAST_TRAIN_SAVE\n";

    int headerStats[6] = { playerFloor, playerRoom, energy, time, score, emergencyTripsLeft };
    for (int i = 0; i < 6; i++) {
        saveFile << headerStats[i];
        if (i < 5) 
            saveFile << " ";
    }
    saveFile << endl;

    saveFile << inventoryCount << endl;
    const char* invPtr = inventory;
    for (int i = 0; i < inventoryCount; i++) {
        saveFile << *(invPtr + i) << " ";
    }
    saveFile << endl;

    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        if (objectives[i]) saveFile << "1 ";
        else saveFile << "0 ";
    }
    saveFile << endl;

    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            int totalInRoom = entityCounts[f][r];
            saveFile << totalInRoom;

            int e = 0;
            while (e < totalInRoom) {
                saveFile << " " << roomEntities[f][r][e];
                e++;
            }
            saveFile << endl;
        }
    }
    bool savedOk = saveFile.good();
    saveFile.close();
    return savedOk;
}
bool loadGameStateFromFile(const char* filename, int& playerFloor, int& playerRoom, int& energy, int& time, int& score, char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft, char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    ifstream fin(filename);
    if (!fin.is_open()) 
        return false;

    char fileHeader[MAX_LINE_LEN];
    if (!(fin >> fileHeader) || !stringEquals(fileHeader, "LAST_TRAIN_SAVE")) {
        return false;
    }
    int headerData[7];
    for (int i = 0; i < 7; i++) {
        if (!(fin >> headerData[i])) 
            return false;
    }
    if (headerData[0] < 1 || headerData[0] > NUM_FLOORS) 
        return false;
    if (headerData[1] < 1 || headerData[1] > ROOMS_PER_FLOOR) 
        return false;
    if (headerData[2] < 0 || headerData[2] > MAX_ENERGY) 
        return false;
    if (headerData[3] < 0 || headerData[3] > MAX_TIME) 
        return false;
    if (headerData[4] < 0) 
        return false;
    if (headerData[5] < 0 || headerData[5] > 10) 
        return false;
    if (headerData[6] < 0 || headerData[6] > MAX_INVENTORY_CAPACITY) 
        return false;

    int savedBagCount = headerData[6];
    char savedBag[MAX_INVENTORY_CAPACITY];
    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++) {
        if (i < savedBagCount) {
            if (!(fin >> savedBag[i])) 
                return false;
        } else {
            savedBag[i] = ENT_NONE;
        }
    }
    bool savedGoals[NUM_OBJECTIVES];
    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        int flagValue;
        if (!(fin >> flagValue)) 
            return false;
        switch (flagValue) {
            case 0:  savedGoals[i] = false; 
                break;
            case 1:  savedGoals[i] = true;  
                break;
            default: return false;
        }
    }
    char savedRooms[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
    int savedRoomCounts[NUM_FLOORS][ROOMS_PER_FLOOR];

    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            int count;
            if (!(fin >> count) || count < 0 || count > MAX_ENTITIES_PER_ROOM) 
                return false;
            savedRoomCounts[f][r] = count;

            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++) {
                if (e < count) {
                    if (!(fin >> savedRooms[f][r][e])) 
                        return false;
                } else {
                    savedRooms[f][r][e] = ENT_NONE;
                }
            }
        }
    }
    playerFloor = headerData[0];
    playerRoom = headerData[1];
    energy = headerData[2];
    time = headerData[3];
    score = headerData[4];
    emergencyTripsLeft = headerData[5];
    inventoryCount = savedBagCount;

    char* invDst = inventory;
    const char* invSrc = savedBag;
    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++) {
        *(invDst + i) = *(invSrc + i);
    }
    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        objectives[i] = savedGoals[i];
    }
    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            entityCounts[f][r] = savedRoomCounts[f][r];
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++) {
                roomEntities[f][r][e] = savedRooms[f][r][e];
            }
        }
    }
    return true;
}
void writeGameSummaryReport(const char* filename, int score, int remainingEnergy, int remainingTime, const bool objectives[NUM_OBJECTIVES], bool victory) {
    ofstream fout(filename);
    if (!fout.is_open()) {
        cout << "Could not write " << filename << endl;
        return;
    }
    int completedGoals = 0;
    const bool* goalPtr = objectives;
    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        if (*(goalPtr + i)) {
            completedGoals++;
        }
    }
    const char* metricLabels[3] = {
        "Final score: ",
        "Energy left: ",
        "Time left: "
    };
    int metricValues[3] = { score, remainingEnergy, remainingTime };

    fout << "THE LAST TRAIN - GAME SUMMARY\n";
    fout << "Result: " << (victory ? "VICTORY\n" : "DEFEAT\n");

    for (int i = 0; i < 3; i++) {
        fout << metricLabels[i] << metricValues[i] << endl;
    }
    fout << "Objectives completed: " << completedGoals << " / " << NUM_OBJECTIVES << endl;

    int i = 0;
    while (i < NUM_OBJECTIVES) {
        const char* statusText = *(goalPtr + i) ? "yes" : "no";
        fout << "  objective " << i << ": " << statusText << endl;
        i++;
    }
}

