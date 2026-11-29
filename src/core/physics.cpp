#include "physics.h"
#include "util.h"

bool isDirectlyConnected(int fromF, int fromR, int toF, int toR, const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1], char& outConnType) {
    outConnType = CONN_NONE;

    if (fromF < 1 || fromF > NUM_FLOORS || toF < 1 || toF > NUM_FLOORS) 
        return false;
    if (fromR < 1 || fromR > ROOMS_PER_FLOOR || toR < 1 || toR > ROOMS_PER_FLOOR) 
        return false;
    if (fromF == toF && fromR == toR) 
        return false;

    int floorDiff = (toF > fromF) ? (toF - fromF) : (fromF - toF);
    int roomDiff  = (toR > fromR) ? (toR - fromR) : (fromR - toR);

    if (floorDiff == 0 && roomDiff == 1) {
        int leftRoom = fromR;
        if (toR < fromR) {
            leftRoom = toR;
        }
        outConnType = horizontalConn[fromF - 1][leftRoom - 1];
        return outConnType != CONN_NONE;
    }
    if (floorDiff > 0) {
        if (fromR == 1 && toR == 1 && floorDiff == 1) {
            bool isBlockedGap = ((fromF == 3 && toF == 4) || (fromF == 4 && toF == 3));
            if (!isBlockedGap) {
                outConnType = 'S';
            }
        }
        bool isFloor1And2 = (floorDiff == 1) && (fromF + toF == 3);
        bool isLift1Zone  = (fromR == 2 || fromR == 3) && (toR == 2 || toR == 3);
        if (isFloor1And2 && isLift1Zone) {
            outConnType = '1';
        }
        if (fromR == 4 && toR == 4) {
            bool validStart = false;
            bool validEnd   = false;
            switch (fromF) {
                case 2: 
                case 4: 
                case 5: validStart = true; 
                    break;
            }
            switch (toF) {
                case 2: 
                case 4: 
                case 5: validEnd = true; 
                    break;
            }
            if (validStart && validEnd) {
                outConnType = '2';
            }
        }
    }
    return outConnType != CONN_NONE;
}
bool canTraverse(int targetFloor, int targetRoom, char connType, const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, int emergencyTripsLeft, bool lift2Operational) {
    bool isValidFloor = (targetFloor >= 1 && targetFloor <= NUM_FLOORS);
    bool isValidRoom  = (targetRoom >= 1 && targetRoom <= ROOMS_PER_FLOOR);
    if (!isValidFloor || !isValidRoom) {
        return false;
    }
    switch (connType) {
        case CONN_NONE:
        case CONN_SOLID_WALL:
            return false;
        case CONN_LOCKED_DOOR: {
            bool hasMasterKey = hasItem(inventory, inventoryCount, ENT_MASTER_KEY);
            return hasMasterKey;
        }
        case '2': {
            bool hasNormalLiftAccess = lift2Operational && hasItem(inventory, inventoryCount, ENT_LIFT_PASS);
            bool hasEmergencyAccess  = (emergencyTripsLeft > 0) && hasItem(inventory, inventoryCount, ENT_EMERGENCY_CARD);
            return (hasNormalLiftAccess || hasEmergencyAccess);
        }
        case CONN_DOOR:
        case CONN_WINDOW:
        case 'S':
        case '1':
            return true;
        default:
            return false;
    }
}
void applyResourceDelta(int& energy, int& time, int deltaEnergy, int deltaTime) {
    int updatedEnergy = energy + deltaEnergy;
    if (updatedEnergy < 0) 
        updatedEnergy = 0;
    if (updatedEnergy > MAX_ENERGY) 
        updatedEnergy = MAX_ENERGY;
    energy = updatedEnergy;

    int updatedTime = time + deltaTime;
    if (updatedTime < 0) 
        updatedTime = 0;
    if (updatedTime > MAX_TIME) 
        updatedTime = MAX_TIME;
    time = updatedTime;
}
void applyScoreDelta(int& score, int deltaScore) {
    int updatedScore = score + deltaScore;
    if (updatedScore < 0) {
        score = 0;
    } 
    else {
        score = updatedScore;
    }
}
bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, char itemSymbol) {
    const char* bagPtr = inventory;
    int i = 0;
    while (i < inventoryCount) {
        if (*(bagPtr + i) == itemSymbol) {
            return true;
        }
        i++;
    }
    return false;
}
bool addItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol) {
    bool isBagFull = (inventoryCount >= MAX_INVENTORY_CAPACITY);
    if (isBagFull) {
        return false;
    }
    inventory[inventoryCount++] = itemSymbol;
    return true;
}
bool removeItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol) {
    int foundIndex = -1;
    for (int i = 0; i < inventoryCount; i++) {
        if (inventory[i] == itemSymbol) {
            foundIndex = i;
            break;
        }
    }
    if (foundIndex == -1) {
        return false;
    }
    for (int i = foundIndex; i < inventoryCount - 1; i++) {
        inventory[i] = inventory[i + 1];
    }
    inventoryCount--;
    return true;
}
