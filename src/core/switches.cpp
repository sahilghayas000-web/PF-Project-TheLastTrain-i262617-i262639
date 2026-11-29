#include "switches.h"
#include "physics.h"
#include "util.h"

bool canUseLift1(int fromFloor, int toFloor) {
    bool isDifferentFloor = (fromFloor != toFloor);
    bool isFloor1And2     = (fromFloor + toFloor == 3) && (fromFloor >= 1 && toFloor >= 1);
    return (isDifferentFloor && isFloor1And2);
}
bool canUseLift2(int fromFloor, int toFloor, bool lift2Operational, int emergencyTripsLeft) {
    if (fromFloor == toFloor) return false;

    bool isValidStart = false;
    bool isValidEnd   = false;

    switch (fromFloor) {
        case 2: 
        case 4: 
        case 5: isValidStart = true; 
            break;
    }
    switch (toFloor) {
        case 2: 
        case 4: 
        case 5: isValidEnd = true; 
            break;
    }
    if (!isValidStart || !isValidEnd) {
        return false;
    }
    bool hasEmergencyTrips = (emergencyTripsLeft > 0);
    return (lift2Operational || hasEmergencyTrips);
}
bool unlockFloor3Door(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount) {
    bool hasMasterKey = hasItem(inventory, inventoryCount, ENT_MASTER_KEY);
    return hasMasterKey;
}
bool installFuseControlPanel(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, bool objectives[NUM_OBJECTIVES], int& score) {
    bool isAlreadyInstalled = objectives[OBJ_FUSE_INSTALLED];
    if (isAlreadyInstalled) {
        return false;
    }
    bool fuseConsumed = removeItem(inventory, inventoryCount, ENT_FUSE);
    if (!fuseConsumed) {
        return false;
    }
    objectives[OBJ_FUSE_INSTALLED] = true;
    objectives[OBJ_LIFT2_ACTIVE]   = true;
    applyScoreDelta(score, SCORE_INSTALL_FUSE);
    return true;
}
bool verifyCabinetCode(const char* enteredCode, const bool objectives[NUM_OBJECTIVES]) {
    if (enteredCode == nullptr) 
        return false;
    bool allCluesFound = (objectives[OBJ_CLUE_4] &&  objectives[OBJ_CLUE_2] && objectives[OBJ_CLUE_7]);
    if (!allCluesFound) {
        return false;
    }
    const char expectedDigits[] = { '4', '2', '7', '\0' };
    for (int i = 0; i < 4; i++) {
        if (enteredCode[i] != expectedDigits[i]) {
            return false;
        }
    }
    return true;
}