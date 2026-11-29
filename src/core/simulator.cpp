#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "level.h"
#include "util.h"
#include <iostream>
using namespace std;

int textToInt(const char* text);

const char* SAVE_FILE = "out/savegame.txt";
const char* SUMMARY_FILE = "out/game_summary.txt";

int splitWords(const char* line, char words[3][MAX_NAME_LEN]) {
    int wordCount = 0;
    int charPos = 0;
    bool insideWord = false;

    for (int i = 0; line[i] != '\0'; i++) {
        char currentChar = line[i];
        bool isSpace = (currentChar == ' ' || currentChar == '\t');

        if (isSpace) {
            if (insideWord) {
                words[wordCount][charPos] = '\0';
                wordCount++;
                charPos = 0;
                insideWord = false;
                if (wordCount == 3) 
                    break;
            }
        } 
        else {
            insideWord = true;
            if (charPos < MAX_NAME_LEN - 1) {
                words[wordCount][charPos] = currentChar;
                charPos++;
            }
        }
    }
    if (insideWord && wordCount < 3) {
        words[wordCount][charPos] = '\0';
        wordCount++;
    }
    return wordCount;
}
void removeFromRoom(char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int& entityCount, int floor, int room, int index) {
    if (index < 0 || index >= entityCount) 
        return;
    char* roomItems = roomEntities[floor - 1][room - 1];
    for (int i = index; i < entityCount - 1; i++) {
        roomItems[i] = roomItems[i + 1];
    }
    entityCount--;
    roomItems[entityCount] = ENT_NONE;
}
bool handleMoveCommand(int targetFloor, int targetRoom, int& currentFloor, int& currentRoom, int& energy, int& time,const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1], const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, int& emergencyTripsLeft, bool lift2Operational) {
    char connectionType = CONN_NONE;

    if (!isDirectlyConnected(currentFloor, currentRoom, targetFloor, targetRoom, horizontalConn, connectionType)) {
        cout << "That room is not next to you.\n";
        return false;
    }
    if (connectionType == CONN_SOLID_WALL) {
        cout << "There is a solid wall.\n";
        return false;
    }
    if (connectionType == '1' && !canUseLift1(currentFloor, targetFloor)) {
        return false;
    }
    if (connectionType == '2' && !canUseLift2(currentFloor, targetFloor, lift2Operational, emergencyTripsLeft)) {
        cout << "Lift 2 does not work. Install the Fuse or use an emergency trip.\n";
        return false;
    }
    if (!canTraverse(targetFloor, targetRoom, connectionType, inventory, inventoryCount, emergencyTripsLeft, lift2Operational)) {
        if (connectionType == CONN_LOCKED_DOOR) {
            cout << "The door is locked. You need the Master Key (<).\n";
        } 
        else {
            cout << "You cannot go there now (Lift 2 needs the Lift Pass or an Emergency Card).\n";
        }
        return false;
    }
    if (connectionType == '2') {
        bool hasNormalAccess = lift2Operational && hasItem(inventory, inventoryCount, ENT_LIFT_PASS);
        if (!hasNormalAccess) {
            emergencyTripsLeft--;
        }
    }
    int energyCost = COST_MOVE_ORDINARY_ENERGY;
    int timeCost   = COST_MOVE_ORDINARY_TIME;

    switch (connectionType) {
        case CONN_WINDOW:
            energyCost = COST_MOVE_WINDOW_ENERGY;
            timeCost   = COST_MOVE_WINDOW_TIME;
            break;
        case '1':
        case '2':
            energyCost = COST_MOVE_LIFT_ENERGY;
            timeCost   = COST_MOVE_LIFT_TIME;
            break;
    }
    applyResourceDelta(energy, time, energyCost, timeCost);
    currentFloor = targetFloor;
    currentRoom  = targetRoom;
    cout << "You moved to F" << currentFloor << "-R" << currentRoom << " (" << getRoomName(currentFloor, currentRoom) << ").\n";
    return true;
}
bool handleInspectCommand(int currentFloor, int currentRoom, int& energy, int& time, const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int entityCount, bool objectives[NUM_OBJECTIVES], int& score) {
    applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);
    renderRoomDetails(currentFloor, currentRoom, roomEntities, entityCount);

    const char* roomItems = roomEntities[currentFloor - 1][currentRoom - 1];

    for (int i = 0; i < entityCount; i++) {
        char itemSymbol = roomItems[i];
        int clueObjective = -1;
        char discoveredDigit = '\0';

        switch (itemSymbol) {
            case ENT_CLUE_4:
                clueObjective = OBJ_CLUE_4;
                discoveredDigit = '4';
                break;
            case ENT_CLUE_2:
                clueObjective = OBJ_CLUE_2;
                discoveredDigit = '2';
                break;
            case ENT_CLUE_7:
                clueObjective = OBJ_CLUE_7;
                discoveredDigit = '7';
                break;
        }
        if (clueObjective != -1 && !objectives[clueObjective]) {
            objectives[clueObjective] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            cout << "You found a clue: digit " << discoveredDigit << ".\n";
        }
    }
    return true;
}
bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom, int& energy, int& time, int& score, char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int& entityCount, char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, bool objectives[NUM_OBJECTIVES]) {
    const char* roomItems = roomEntities[currentFloor - 1][currentRoom - 1];

    int foundSlot = -1;
    for (int i = 0; i < entityCount; i++) {
        if (roomItems[i] == itemSymbol) {
            foundSlot = i;
            break;
        }
    }
    if (foundSlot == -1) {
        cout << "There is no '" << itemSymbol << "' in this room.\n";
        return false;
    }
    switch (itemSymbol) {
        case ENT_CONTROL_PANEL:
        case ENT_CLUE_4:
        case ENT_CLUE_2:
        case ENT_CLUE_7:
            cout << "You cannot pick that up. (Clues are read with 'inspect'.)\n";
            return false;
        case ENT_PASSENGER:
            if (!removeItem(inventory, inventoryCount, ENT_MEDICAL_KIT)) {
                cout << "You need the Medical Kit (%) to help the passenger.\n";
                return false;
            }
            objectives[OBJ_PASSENGER_RESCUED] = true;
            applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
            cout << "The injured passenger is rescued!\n";
            break;
        case ENT_CAT:
            if (!hasItem(inventory, inventoryCount, ENT_CAT_CARRIER)) {
                cout << "You need the Cat Carrier (@) first.\n";
                return false;
            }
            objectives[OBJ_CAT_SECURED] = true;
            applyScoreDelta(score, SCORE_SECURE_CAT);
            cout << "The cat is safe in the carrier!\n";
            break;
        default: {
            if (itemSymbol == ENT_CABINET_TRAIN_KEY && !objectives[OBJ_CABINET_UNLOCKED]) {
                cout << "The cabinet is locked. Use: unlock <code>\n";
                return false;
            }
            if (!addItem(inventory, inventoryCount, itemSymbol)) {
                cout << "Your inventory is full.\n";
                return false;
            }
            cout << "You picked up " << getEntityName(itemSymbol) << endl;

            if (itemSymbol == ENT_MASTER_KEY) {
                objectives[OBJ_MASTER_KEY] = true;
                applyScoreDelta(score, SCORE_KEY_COLLECT);
            } else if (itemSymbol == ENT_FUSE) {
                objectives[OBJ_FUSE_COLLECTED] = true;
            } else if (itemSymbol == ENT_LIFT_PASS) {
                objectives[OBJ_LIFT_PASS] = true;
                applyScoreDelta(score, SCORE_LIFT_PASS);
            } else if (itemSymbol == ENT_CAT_CARRIER) {
                objectives[OBJ_CAT_CARRIER] = true;
            } else if (itemSymbol == ENT_CABINET_TRAIN_KEY) {
                objectives[OBJ_TRAIN_KEY] = true;
                applyScoreDelta(score, SCORE_TRAIN_KEY);
            }
            break;
        }
    }
    removeFromRoom(roomEntities, entityCount, currentFloor, currentRoom, foundSlot);
    applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);
    return true;
}
bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom, int& energy, int& time, int& score, char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, bool objectives[NUM_OBJECTIVES]) {
    bool isOwned = hasItem(inventory, inventoryCount, itemSymbol);
    if (!isOwned) {
        cout << "You do not have '" << itemSymbol << "'.\n";
        return false;
    }
    switch (itemSymbol) {
        case ENT_ENERGY_PACK:
            removeItem(inventory, inventoryCount, itemSymbol);
            applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);
            cout << "Energy +" << BONUS_ENERGY_PACK << endl;
            break;
        case ENT_EMERGENCY_TOOLKIT:
            removeItem(inventory, inventoryCount, itemSymbol);
            applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);
            cout << "Energy +" << BONUS_EMERGENCY_TOOLKIT << endl;
            break;
        case ENT_OBSERVATION_TOKEN:
            removeItem(inventory, inventoryCount, itemSymbol);
            applyResourceDelta(energy, time, 0, BONUS_OBSERVATION_TOKEN);
            cout << "Time +" << BONUS_OBSERVATION_TOKEN << endl;
            break;
        case ENT_FUSE: {
            bool isControlRoom = (currentFloor == 3 && currentRoom == 4);
            if (!isControlRoom) {
                cout << "The Fuse goes into the Control Panel in F3-R4.\n";
                return false;
            }
            if (!installFuseControlPanel(inventory, inventoryCount, objectives, score)) {
                return false;
            }
            cout << "Fuse installed. Lift 2 is working now.\n";
            break;
        }
        case ENT_CABINET_TRAIN_KEY: {
            bool isTrainPlatform = (currentFloor == 5 && currentRoom == 2);
            if (!isTrainPlatform) {
                cout << "The Train Key is used at the train (F5-R2).\n";
                return false;
            }
            bool bothRescued = (objectives[OBJ_PASSENGER_RESCUED] && objectives[OBJ_CAT_SECURED]);
            if (!bothRescued) {
                cout << "Rescue the passenger and the cat before you start the train.\n";
                return false;
            }
            objectives[OBJ_TRAIN_PREPARED] = true;
            objectives[OBJ_MISSION_WON] = true;
            applyScoreDelta(score, SCORE_PREPARE_TRAIN);
            applyScoreDelta(score, SCORE_MISSION_VICTORY);
            cout << "The train starts. Everybody is safe!\n";
            break;
        }
        default:
            cout << getEntityName(itemSymbol) << " cannot be used like this.\n";
            return false;
    }
    applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
    return true;
}
bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom, bool objectives[NUM_OBJECTIVES], int& score, char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int& entityCount) {
    bool isSecurityRoom = (currentFloor == 5 && currentRoom == 1);
    if (!isSecurityRoom) {
        cout << "The cabinet is in F5-R1.\n";
        return false;
    }
    if (objectives[OBJ_CABINET_UNLOCKED]) {
        cout << "The cabinet is already open.\n";
        return false;
    }
    if (!verifyCabinetCode(code, objectives)) {
        cout << "Wrong code (or you have not found all 3 clues).\n";
        return false;
    }
    objectives[OBJ_CABINET_UNLOCKED] = true;
    applyScoreDelta(score, SCORE_CABINET_UNLOCK);
    cout << "Click! The cabinet is open. Collect the Train Key (^).\n";

    char* roomItems = roomEntities[currentFloor - 1][currentRoom - 1];
    bool keyAlreadyInRoom = false;

    for (int i = 0; i != entityCount; i++) {
        if (roomItems[i] == ENT_CABINET_TRAIN_KEY) {
            keyAlreadyInRoom = true;
            break;
        }
    }
    if (!keyAlreadyInRoom && entityCount < MAX_ENTITIES_PER_ROOM) {
        roomItems[entityCount++] = ENT_CABINET_TRAIN_KEY;
    }
    return true;
}
// 1. Returns true when the player wins or runs out of energy/time
bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES]) {
    bool isMissionWon    = objectives[OBJ_MISSION_WON];
    bool isOutOfEnergy   = (energy <= 0);
    bool isOutOfTime     = (time <= 0);

    if (isMissionWon || isOutOfEnergy || isOutOfTime) {
        return true;
    }
    return false;
}
void showHelp() {
    const char* helpLines[6] = {
        "Commands:",
        "  2 3        move to floor 2, room 3 (just type the two numbers)",
        "  <          type an item symbol to pick it up (or use it if you carry it)",
        "  4 / 2 / 7  type a clue digit in its room to read the clue",
        "  427        type 3 digits in F5-R1 to open the cabinet",
        "  goals | help | save | load | quit"
    };
    for (int i = 0; i < 6; i++) {
        cout << helpLines[i] << "\n";
    }
}
void showExits(int floor, int room, const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1], const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, int emergencyTripsLeft, bool lift2Operational) {
    cout << "You can go to:\n";
    int exitCount = 0;

    for (int f = 1; f <= NUM_FLOORS; f++) {
        for (int r = 1; r <= ROOMS_PER_FLOOR; r++) {
            char connectionType = CONN_NONE;
            if (!isDirectlyConnected(floor, room, f, r, horizontalConn, connectionType) ||
                connectionType == CONN_SOLID_WALL) {
                continue;
            }
            const char* pathLabel = "path";
            switch (connectionType) {
                case CONN_DOOR:        
                    pathLabel = "door";        
                    break;
                case CONN_WINDOW:      
                    pathLabel = "window";      
                    break;
                case CONN_LOCKED_DOOR: 
                    pathLabel = "locked door"; 
                    break;
                case 'S':              
                    pathLabel = "stairs";      
                    break;
                case '1':              
                    pathLabel = "Lift 1";      
                    break;
                case '2':              
                    pathLabel = "Lift 2";      
                    break;
            }
            bool isPassable = canTraverse(f, r, connectionType, inventory, inventoryCount, emergencyTripsLeft, lift2Operational);
            cout << "  " << f << " " << r << "  (F" << f << "-R" << r << " - " << getRoomName(f, r) << ", " << pathLabel;

            if (isPassable) {
                cout << ")\n";
            } 
            else {
                cout << ", blocked now)\n";
            }
            exitCount++;
        }
    }
    if (exitCount == 0) {
        cout << "  nowhere\n";
    }
}
void runSimulation(int& playerFloor, int& playerRoom, int& energy, int& time, int& score, char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft, char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1], char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    char inputLine[MAX_LINE_LEN];
    char words[3][MAX_NAME_LEN];

    bool playerQuit = false;
    bool startChosen = false;
    do {
        cout << "Choose your start room (floor room, for example: 1 1): ";
        if (!cin.getline(inputLine, MAX_LINE_LEN)) {
            if (cin.eof()) {
                playerQuit = true;
                break;
            }
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "Line too long.\n";
            continue;
        }
        int wordCount = splitWords(inputLine, words);
        int chosenFloor = -1;
        int chosenRoom  = -1;
        if (wordCount == 2) {
            chosenFloor = textToInt(words[0]);
            chosenRoom  = textToInt(words[1]);
        }

        if (chosenFloor != -1 && chosenRoom != -1 && validateStartingRoom(chosenFloor, chosenRoom, horizontalConn, roomEntities, entityCounts)) {
            playerFloor = chosenFloor;
            playerRoom  = chosenRoom;
            startChosen = true;
        } else {
            cout << "Please type two numbers: floor 1-5 and room 1-4.\n";
        }
    } while (!startChosen);
    showHelp();

    while (!checkEndConditions(energy, time, objectives) && !playerQuit) {
        int floorIdx = playerFloor - 1;
        int roomIdx  = playerRoom - 1;
        bool lift2Ready = objectives[OBJ_LIFT2_ACTIVE];

        renderAsciiBuilding(playerFloor, playerRoom);
        renderDashboard(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, emergencyTripsLeft);
        renderRoomDetails(playerFloor, playerRoom, roomEntities, entityCounts[floorIdx][roomIdx]);
        showExits(playerFloor, playerRoom, horizontalConn, inventory, inventoryCount, emergencyTripsLeft, lift2Ready);

        cout << "Type: two numbers to move (e.g. 2 3), a symbol to pick up / use it, or 3 digits for the cabinet code.\n";
        cout << "> ";

        if (!cin.getline(inputLine, MAX_LINE_LEN)) {
            if (cin.eof()) {
                playerQuit = true;
                break;
            }
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "Line too long.\n";
            continue;
        }
        int wordCount = splitWords(inputLine, words);
        if (wordCount == 0) 
            continue;

        int firstNumber  = textToInt(words[0]);
        int secondNumber = -1;
        if (wordCount == 2) {
            secondNumber = textToInt(words[1]);
        }
        bool isMovePair   = (wordCount == 2 && firstNumber != -1 && secondNumber != -1);
        bool isSingleChar = (wordCount == 1 && words[0][1] == '\0');
        bool isDigitCode  = (wordCount == 1 && firstNumber != -1 && words[0][1] != '\0');

        if (isMovePair) {
            handleMoveCommand(firstNumber, secondNumber, playerFloor, playerRoom, energy, time, horizontalConn, inventory, inventoryCount, emergencyTripsLeft, lift2Ready);
        } 
        else if (isSingleChar) {
            char symbol = words[0][0];
            const char* currentRoomItems = roomEntities[floorIdx][roomIdx];

            bool foundInRoom = false;
            for (int i = 0; i < entityCounts[floorIdx][roomIdx]; i++) {
                if (currentRoomItems[i] == symbol) {
                    foundInRoom = true;
                    break;
                }
            }
            bool isClueSymbol = (symbol == ENT_CLUE_4 || symbol == ENT_CLUE_2 || symbol == ENT_CLUE_7);
            if (isClueSymbol) {
                if (foundInRoom) {
                    handleInspectCommand(playerFloor, playerRoom, energy, time, roomEntities, entityCounts[floorIdx][roomIdx], objectives, score);
                } 
                else {
                    cout << "There is no clue '" << symbol << "' here.\n";
                }
            } 
            else if (foundInRoom) {
                bool collected = handleCollectCommand(symbol, playerFloor, playerRoom, energy, time, score, roomEntities, entityCounts[floorIdx][roomIdx], inventory, inventoryCount, objectives);
                if (collected && symbol == ENT_EMERGENCY_CARD) {
                    emergencyTripsLeft = 3;
                }
            } 
            else if (hasItem(inventory, inventoryCount, symbol)) {
                handleUseCommand(symbol, playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, objectives);
            }
            else {
                cout << "'" << symbol << "' is not in this room and not in your inventory.\n";
            }
        } 
        else if (isDigitCode) {
            bool unlocked = handleUnlockCabinetCommand(words[0], playerFloor, playerRoom, objectives, score, roomEntities, entityCounts[floorIdx][roomIdx]);
            if (unlocked) {
                applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
            }
        } 
        else if (stringEquals(words[0], "goals")) {
            renderObjectivesChecklist(objectives);
        } 
        else if (stringEquals(words[0], "help")) {
            showHelp();
        } 
        else if (stringEquals(words[0], "save")) {
            bool saved = saveGameStateToFile(SAVE_FILE, playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, objectives, emergencyTripsLeft, roomEntities, entityCounts);
            if (saved) 
                cout << "Game saved.\n";
            else 
                cout << "Could not save the game.\n";
        } 
        else if (stringEquals(words[0], "load")) {
            bool loaded = loadGameStateFromFile(SAVE_FILE, playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, objectives, emergencyTripsLeft, roomEntities, entityCounts);
            if (loaded) 
                cout << "Game loaded.\n";
            else 
                cout << "Could not load the save file. Nothing was changed.\n";
        }
        else if (stringEquals(words[0], "quit")) {
            playerQuit = true;
        }
        else {
            cout << "Unknown or incomplete command (type help). Nothing was spent.\n";
        }
    }
    bool victory = objectives[OBJ_MISSION_WON];
    objectives[OBJ_MISSION_FAILED] = !victory;
    printHeader("GAME OVER");

    if (victory) {
        cout << "VICTORY! Final score: " << score << endl;
    } 
    else if (playerQuit) {
        cout << "You left the game. Final score: " << score << endl;
    } 
    else {
        cout << "DEFEAT. You ran out of Energy or Time. Final score: " << score << endl;
    }
    writeGameSummaryReport(SUMMARY_FILE, score, energy, time, objectives, victory);
}
