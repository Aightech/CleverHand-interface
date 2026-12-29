#ifndef SIM_PREFERENCES_H
#define SIM_PREFERENCES_H
#include <Arduino.h>
#include <cstdlib>
struct Preferences // Wi-Fi credentials exist when SIM_WIFI is set
{
    void begin(const char *, bool) {}
    void end() {}
    void putString(const char *, const String &) {}
    String getString(const char *, const char *def) { return getenv("SIM_WIFI") ? "sim" : def; }
};
#endif
