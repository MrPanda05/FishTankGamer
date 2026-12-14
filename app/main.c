#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include "../driver/fishtank.h"



int main() {
    FishTankState state;
    int size = sizeof(FishTankState);
    //Using read() and write() from "/dev/fishtank" to use the driver
    int fd = open("/dev/fishtank", O_RDWR);
    if (fd < 0) {
        perror("open");
        return 1;
    }
    //Simple read, get current data of device
    if (read(fd, &state, size) != size) {
        perror("read");
        return -1;
    }
    printf("Current tank state:\n");
    printf("Temperature: %d.%02d\n", state.data.currentTemperature / 100, state.data.currentTemperature % 100);

    //Simple write, update the device with new data
    
    state.data.currentTemperature   = 2600;
    if (write(fd, &state, size) != size) {
        perror("write");
        return 1;
    }
    //Using ioctl to communicate with the device
    FishTankState stateIOT;
    if (ioctl(fd, FISH_GET_STATE, &stateIOT) < 0){
        perror("FISH_GET_STATE");
    }
    stateIOT.data.currentPH = 90;
    if (ioctl(fd, FISH_SET_TARGET, &stateIOT.data) < 0) {
        perror("FISH_SET_TARGET");
    }
    if(ioctl(fd, FISH_ADD) < 0){
        perror("FISH_ADD");
    }
    if(ioctl(fd, FISH_ADD) < 0){
        perror("FISH_ADD");
    }
    if(ioctl(fd, FISH_ADD) < 0){
        perror("FISH_ADD");
    }
    if(ioctl(fd, FISH_REMOVE) < 0){
        perror("FISH_REMOVE");
    }

    printf("Current tank state using ioctl:\n");
    printf("Temperature: %d.%02d\n", stateIOT.data.currentTemperature / 100, stateIOT.data.currentTemperature % 100);
    close(fd);
    return 0;
}
