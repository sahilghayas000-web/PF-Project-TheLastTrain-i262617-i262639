#include "level.h"
#include "physics.h"
#include "switches.h"
#include "util.h"
#include <fstream>
#include <iostream>
using namespace std;

const char* getEntityName(char entitySymbol) {
    switch (entitySymbol) {
        case ENT_MASTER_KEY:        
            return "Master Key";
        case ENT_CLUE_4:            
            return "Clue Digit 4";
        case ENT_CLUE_2:            
            return "Clue Digit 2";
        case ENT_CLUE_7:            
            return "Clue Digit 7";
        case ENT_CABINET_TRAIN_KEY: 
            return "Train Key";
        case ENT_FUSE:              
            return "Fuse";
        case ENT_CONTROL_PANEL:     
            return "Control Panel";
        case ENT_LIFT_PASS:         
            return "Lift Pass";
        case ENT_EMERGENCY_CARD:    
            return "Emergency Access Card";
        case ENT_PASSENGER:         
            return "Injured Passenger";
        case ENT_MEDICAL_KIT:       
            return "Medical Kit";
        case ENT_CAT:               
            return "Cat";
        case ENT_CAT_CARRIER:       
            return "Cat Carrier";
        case ENT_ENERGY_PACK:       
            return "Energy Pack";
        case ENT_EMERGENCY_TOOLKIT: 
            return "Emergency Toolkit";
        case ENT_OBSERVATION_TOKEN: 
            return "Observation Token";
        default:                    
            return "Unknown";
    }
}
const char* getRoomName(int floor, int room) {
    if (floor == 1) {
        if (room == 1) 
            return "Entrance Lobby";
        if (room == 2) 
            return "Reception";
        if (room == 3) 
            return "Waiting Area";
        if (room == 4) 
            return "Utility Room";
    } 
    else if (floor == 2) {
        if (room == 1) 
            return "Lounge";
        if (room == 2) 
            return "Archive";
        if (room == 3) 
            return "Lab";
        if (room == 4) 
            return "Meeting Room";
    } 
    else if (floor == 3) {
        if (room == 1) 
            return "Stairwell Annex";
        if (room == 2) 
            return "Security Vestibule";
        if (room == 3) 
            return "Animal Room";
        if (room == 4) 
            return "Control Room";
    } else if (floor == 4) {
        if (room == 1) 
            return "First Aid Station";
        if (room == 2) 
            return "Medical Room";
        if (room == 3) 
            return "Maintenance Corridor";
        if (room == 4) 
            return "Office";
    } 
    else if (floor == 5) {
        if (room == 1) 
            return "Security Room";
        if (room == 2) 
            return "Train Boarding Platform";
        if (room == 3) 
            return "Storage Room";
        if (room == 4) 
            return "Observation Deck";
    }
    return "Unknown Room";
}
int findLabel(const char* line, int floor, int room) {
    char floorDigit = '0' + floor;
    char roomDigit = '0' + room;

    for (int i = 0; line[i] != '\0'; i++) {
        if (line[i] == 'F' && line[i + 1] == floorDigit && line[i + 2] == '-' && line[i + 3] == 'R' && line[i + 4] == roomDigit) {
            return i;
        }
    }
    return -1;
}
bool addEntity(char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR], int floor, int room, char symbol) {
    int currentItemsInRoom = entityCounts[floor][room];
    if (currentItemsInRoom >= MAX_ENTITIES_PER_ROOM) {
        return false;
    }
    roomEntities[floor][room][currentItemsInRoom] = symbol;
    entityCounts[floor][room] = currentItemsInRoom + 1;
    return true;
}
bool loadBuildingMap(const char* filename, char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1], char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    ifstream fin(filename);
    if (!fin.is_open())
        return false;

    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR - 1; r++) 
            horizontalConn[f][r] = CONN_NONE;
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            entityCounts[f][r] = 0;
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++) 
                roomEntities[f][r][e] = ENT_NONE;
        }
    }
    char line[MAX_LINE_LEN];
    bool floorDone[NUM_FLOORS] = { false };
    int floorsDone = 0;
    int symbolFloor = -1;
    int labelCol[ROOMS_PER_FLOOR];

    while (floorsDone < NUM_FLOORS && fin.getline(line, MAX_LINE_LEN)) {
        if (symbolFloor == -1) {
            for (int floor = 1; floor <= NUM_FLOORS; floor++) {
                if (findLabel(line, floor, 1) != -1 && floorDone[floor - 1] == false) {
                    symbolFloor = floor - 1;
                }
            }
            if (symbolFloor != -1) {
                for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
                    labelCol[r] = findLabel(line, symbolFloor + 1, r + 1);
                    if (labelCol[r] == -1) 
                        return false;
                }
                for (int r = 0; r < ROOMS_PER_FLOOR - 1; r++) {
                    for (int i = labelCol[r] + 5; i < labelCol[r + 1]; i++) {
                        if (line[i] == 'D') 
                            horizontalConn[symbolFloor][r] = CONN_DOOR;
                        if (line[i] == 'W') 
                            horizontalConn[symbolFloor][r] = CONN_WINDOW;
                        if (line[i] == '#') 
                            horizontalConn[symbolFloor][r] = CONN_SOLID_WALL;
                        if (line[i] == 'L' && line[i + 1] != '1') 
                            horizontalConn[symbolFloor][r] = CONN_LOCKED_DOOR;
                    }
                }
            }
        } else {
            for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
                for (int i = labelCol[r] - 1; i < labelCol[r] + 10 && line[i] != '\0'; i++) {
                    char symbol = line[i];
                    if (stringEquals(getEntityName(symbol), "Unknown") == false) {
                        addEntity(roomEntities, entityCounts, symbolFloor, r, symbol);
                        if (symbol == ENT_ENERGY_PACK)
                            addEntity(roomEntities, entityCounts, symbolFloor, r, symbol);
                    }
                }
            }
            floorDone[symbolFloor] = true;
            floorsDone++;
            symbolFloor = -1;
        }
    }
    return floorsDone == NUM_FLOORS;
}
int textToInt(const char* text) {
    if (text[0] == '\0')
        return -1;
    int number = 0;
    for (int i = 0; text[i] != '\0'; i++) {
        if (text[i] < '0' || text[i] > '9')
            return -1;
        number = number * 10 + (text[i] - '0');
        if (number > 100000)
            return -1;
    }
    return number;
}
bool loadInitialState(const char* filename, int& playerFloor, int& playerRoom, int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft) {
    ifstream stateFile(filename);
    if (!stateFile.is_open()) 
        return false;

    playerFloor = 1;
    playerRoom = 1;
    energy = INITIAL_ENERGY;
    time = INITIAL_TIME;
    score = INITIAL_SCORE;
    inventoryCount = 0;
    emergencyTripsLeft = 0;

    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++) 
        inventory[i] = ENT_NONE;
    for (int i = 0; i < NUM_OBJECTIVES; i++) 
        objectives[i] = false;

    char settingName[MAX_LINE_LEN];
    char settingValue[MAX_LINE_LEN];

    while (stateFile >> settingName >> settingValue) {
        int numericValue = textToInt(settingValue);
        if (stringEquals(settingName, "INITIAL_ENERGY:")) {
            if (numericValue >= 1 && numericValue <= MAX_ENERGY) 
                energy = numericValue;
            else 
                cout << "Warning: bad INITIAL_ENERGY, using " << INITIAL_ENERGY << "\n";
        } 
        else if (stringEquals(settingName, "INITIAL_TIME:")) {
            if (numericValue >= 1 && numericValue <= MAX_TIME) 
                time = numericValue;
            else 
                
            cout << "Warning: bad INITIAL_TIME, using " << INITIAL_TIME << "\n";
        } else if (stringEquals(settingName, "INITIAL_SCORE:")) {
            if (numericValue >= 0) 
                score = numericValue;
        } 
        else if (stringEquals(settingValue, "YES")) {
            if (stringEquals(settingName, "PASSENGER_RESCUED:")) 
                objectives[OBJ_PASSENGER_RESCUED] = true;
            if (stringEquals(settingName, "CAT_RESCUED:")) 
                objectives[OBJ_CAT_SECURED] = true;
            if (stringEquals(settingName, "CABINET_UNLOCKED:")) 
                objectives[OBJ_CABINET_UNLOCKED] = true;
            if (stringEquals(settingName, "TRAIN_KEY_COLLECTED:")) 
                objectives[OBJ_TRAIN_KEY] = true;
            if (stringEquals(settingName, "FUSE_INSTALLED:")) 
                objectives[OBJ_FUSE_INSTALLED] = true;
            if (stringEquals(settingName, "LIFT_PASS_COLLECTED:")) 
                objectives[OBJ_LIFT_PASS] = true;
            if (stringEquals(settingName, "TRAIN_PREPARED:")) 
                objectives[OBJ_TRAIN_PREPARED] = true;
        }
    }
    return true;
}
bool validateStartingRoom(int startFloor, int startRoom, const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1], const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    if (startFloor < 1 || startFloor > NUM_FLOORS)
        return false;
    if (startRoom < 1 || startRoom > ROOMS_PER_FLOOR)
        return false;

    bool visited[NUM_FLOORS][ROOMS_PER_FLOOR] = { { false } };
    visited[startFloor - 1][startRoom - 1] = true;

    bool hasKey = false, hasFuse = false, hasPass = false, hasCard = false;
    bool changed = true;

    while (changed) {
        changed = false;

        for (int f = 0; f < NUM_FLOORS; f++) {
            for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
                if (!visited[f][r]) 
                    continue;
                for (int e = 0; e < entityCounts[f][r]; e++) {
                    char s = roomEntities[f][r][e];
                    if (s == ENT_MASTER_KEY && !hasKey) { 
                        hasKey = true;  
                        changed = true; }
                    if (s == ENT_FUSE && !hasFuse) { 
                        hasFuse = true; 
                        changed = true; }
                    if (s == ENT_LIFT_PASS && !hasPass) { 
                        hasPass = true; 
                        changed = true; }
                    if (s == ENT_EMERGENCY_CARD && !hasCard) { 
                        hasCard = true; 
                        changed = true; }
                }
            }
        }
        bool lift2Open = (visited[2][3] && hasFuse);

        for (int f = 1; f <= NUM_FLOORS; f++) {
            for (int r = 1; r <= ROOMS_PER_FLOOR; r++) {
                if (!visited[f - 1][r - 1]) 
                    continue;
                for (int f2 = 1; f2 <= NUM_FLOORS; f2++) {
                    for (int r2 = 1; r2 <= ROOMS_PER_FLOOR; r2++) {
                        if (visited[f2 - 1][r2 - 1]) 
                            continue;
                        char type;
                        if (!isDirectlyConnected(f, r, f2, r2, horizontalConn, type))
                            continue;
                        if (type == CONN_SOLID_WALL)
                            continue;
                        if (type == CONN_LOCKED_DOOR && !hasKey)
                            continue;
                        if (type == '2' && !(lift2Open && hasPass) && !hasCard)
                            continue;

                        visited[f2 - 1][r2 - 1] = true;
                        changed = true;
                    }
                }
            }
        }
    }
    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            if (!visited[f][r]) {
                cout << "You cannot start from F" << startFloor << "-R" << startRoom << " (room is locked or trapped).\n";
                return false;
            }
        }
    }
    return true;
}