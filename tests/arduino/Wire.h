#ifndef SIM_WIRE_H
#define SIM_WIRE_H
#include <Arduino.h>
struct SimWire
{
    void setSDA(int) {}
    void setSCL(int) {}
    void begin() {}
    void beginTransmission(uint8_t address);
    void write(uint8_t byte);
    void endTransmission();
};
extern SimWire Wire;
#endif
