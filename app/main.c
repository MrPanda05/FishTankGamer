#include <stdio.h>

typedef struct {
    int currentTemperature;
    int currentAmoniaPercent;
    int currentPH;
    int currentNitratePPM;
    int currentOxygenPercent;
    int currentFishCount;
} FishTankData;

typedef struct {
    int targetTemperature;
    int targetAmoniaPercent;
    int targetPH;
    int targetNitratePPM;
    int targetOxygenPercent;
} FishTankSettings;

typedef struct {
    int write; //if 0, data will be filled with what tank read, will also get current settings, if 1, data will be written into settinmgs and tank will be updated
    FishTankData data;
    FishTankSettings settings;
} FishTankState;


int main() {
    printf("Hello, user!\n");
    return 0;
}
