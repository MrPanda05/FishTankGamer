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
    FishTankData data;
    FishTankSettings settings;
} FishTankState;


int main() {
    printf("Hello, user!\n");
    return 0;
}
