
#ifndef FISH_TANK_H
#define FISH_TANK_H
#include <linux/ioctl.h>
#include <linux/types.h>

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

#define FISH_IOC_MAGIC    'F'
#define FISH_GET_STATE    _IOR(FISH_IOC_MAGIC, 1, FishTankState)
#define FISH_SET_TARGET _IOW(FISH_IOC_MAGIC, 2, FishTankState)
#define FISH_ADD _IO(FISH_IOC_MAGIC, 3)
#define FISH_REMOVE _IO(FISH_IOC_MAGIC, 4)

#endif