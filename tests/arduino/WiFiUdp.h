#ifndef SIM_WIFIUDP_H
#define SIM_WIFIUDP_H
#include <Arduino.h>
struct IPAddress
{
    String toString() { return "127.0.0.1"; }
};
struct WiFiUDP // answers a broadcast as the host does: with its TCP port
{
    bool answer = false;
    void begin(int) {}
    void beginPacket(const char *, int) {}
    void write(const uint8_t *, size_t) {}
    void endPacket() { answer = true; }
    int parsePacket()
    {
        int n = answer ? 2 : 0;
        answer = false;
        return n;
    }
    IPAddress remoteIP() { return {}; }
    int remotePort() { return 12345; }
    int read(char *buffer, int)
    {
        const uint16_t port = 5000;
        memcpy(buffer, &port, 2);
        return 2;
    }
};
#endif
