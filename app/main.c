#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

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
    FishTankState state;
    int fd = open("/dev/fishtank", O_RDWR);
    if (fd < 0) {
        perror("open");
        return 1;
    }
    if (read(fd, &state, sizeof(state)) != sizeof(state)) {
        perror("read");
        return -1;
    }
    
    printf("Current tank state:\n");
    printf("Temperature: %d.%02d\n", state.data.currentTemperature / 100, state.data.currentTemperature % 100);

    return 0;
}
