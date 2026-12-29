// Minimal Arduino API, so that the controller sketches run unmodified on a PC.
// The hardware behind it (modules on the bus) is simulated in ../sim.cpp.
#ifndef SIM_ARDUINO_H
#define SIM_ARDUINO_H
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define BIN 2
#define HEX 16

class String : public std::string
{
    public:
    String(const char *s = "") : std::string(s) {}
    String(const std::string &s) : std::string(s) {}
    String(long v, int base = 10)
    {
        unsigned long u = v < 0 ? -v : v;
        do {
            insert(begin(), "0123456789ABCDEF"[u % base]);
            u /= base;
        } while(u);
        if(v < 0)
            insert(begin(), '-');
    }
    String(int v, int base = 10) : String((long)v, base) {}
    String(unsigned v, int base = 10) : String((long)v, base) {}
};
inline String operator+(const String &a, const String &b) { return String((const std::string &)a + (const std::string &)b); }
inline String operator+(const char *a, const String &b) { return String(a) + b; }
inline String operator+(const String &a, const char *b) { return a + String(b); }

void pinMode(int pin, int mode);
void digitalWrite(int pin, int value);
int digitalRead(int pin);
void delay(unsigned long ms);
void delayMicroseconds(unsigned us);
unsigned long millis();
uint32_t micros();

struct SimSerial // connected to the host through a pseudo-terminal
{
    void begin(long) {}
    void setTimeout(long) {}
    int available();
    int read();
    size_t readBytes(char *buffer, size_t size);
    size_t write(const uint8_t *buffer, size_t size);
    void print(const String &s) { write((const uint8_t *)s.data(), s.size()); }
    void println(const String &s) { print(s + "\r\n"); }
};
extern SimSerial Serial;

#ifdef SIM_XIAO_ESP32S3 // variants/XIAO_ESP32S3/pins_arduino.h
static const uint8_t D0 = 1, D1 = 2, D2 = 3, D3 = 4, D4 = 5, D5 = 6, D6 = 43, D7 = 44;
#endif
#endif
