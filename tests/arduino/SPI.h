#ifndef SIM_SPI_H
#define SIM_SPI_H
#include <Arduino.h>
#define MSBFIRST 1
#define SPI_MODE0 0
#define SPI_MODE1 1
struct SPISettings
{
    SPISettings(long, int, int) {}
};
struct SimSPI
{
    void setRX(int) {}
    void setTX(int) {}
    void setSCK(int) {}
    void begin() {}
    void beginTransaction(SPISettings) {}
    uint8_t transfer(uint8_t out);
};
extern SimSPI SPI;
#endif
