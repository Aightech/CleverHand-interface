// Runs a controller sketch (SIM_SKETCH) on the PC with simulated modules on the bus.
//   sim <number of modules> <LED log file>
// Prints the path of the pseudo-terminal that stands for the USB serial port.
//
// Simulated module (v2 COM_MOD): it takes the address n = its position (1, 2, ...) while SCL is
// pulsed and SDA is held low, answers on SPI while A0..A4 = n, and on I2C at address n.
#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>

#include <chrono>
#include <cstdlib>
#include <poll.h>
#include <sys/ioctl.h>
#include <sys/prctl.h>
#include <signal.h>
#include <termios.h>
#include <thread>
#include <fcntl.h>
#include <unistd.h>
#include <vector>

// SIM_ADDRESS_PINS, SIM_SDA, SIM_SCL: how the board is wired, set in CMakeLists.txt
static const std::vector<int> addressPins = SIM_ADDRESS_PINS;
static int nbModules = 0;
static int nbEdges = 0; // SCL pulses seen by the modules
static int pins[64];
static int tty = -1;
static const char *ledLog = nullptr;

struct Module
{
    uint8_t regs[128];
};
static Module modules[32];
static int spiPos = 0;
static uint8_t spiReg = 0;
static bool spiRead = false;
static std::vector<uint8_t> i2cData;
static uint8_t i2cAddress = 0;

SimSerial Serial;
SimSPI SPI;
SimWire Wire;

void pinMode(int, int) {}
void digitalWrite(int pin, int value)
{
    if(pin == SIM_SCL && value && !pins[pin])
        nbEdges++;
    pins[pin] = value;
    for(int p : addressPins)
        if(p == pin)
            spiPos = 0; // chip select changed
}
int digitalRead(int pin) { return pin == SIM_SDA ? nbEdges >= nbModules : pins[pin]; }
void delay(unsigned long ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms > 20 ? 20 : ms)); }
void delayMicroseconds(unsigned) {}
static auto start = std::chrono::steady_clock::now();
uint32_t micros() { return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count(); }
unsigned long millis() { return micros() / 1000; }

uint8_t SimSPI::transfer(uint8_t out)
{
    int address = 0;
    for(size_t i = 0; i < addressPins.size(); i++) address |= pins[addressPins[i]] << i;
    if(address < 1 || address > nbModules)
        return 0xFF; // nobody selected
    if(spiPos++ == 0) // ADS1293 framing: first byte = read bit + register, then auto-increment
    {
        spiRead = out & 0x80;
        spiReg = out & 0x7F;
        return 0;
    }
    uint8_t &reg = modules[address].regs[spiReg++ & 0x7F];
    if(!spiRead)
        reg = out;
    return reg;
}

void SimWire::beginTransmission(uint8_t address)
{
    i2cAddress = address;
    i2cData.clear();
}
void SimWire::write(uint8_t byte) { i2cData.push_back(byte); }
void SimWire::endTransmission() // same rule as handleI2C_slave() in hc32l110_clvhd
{
    if(i2cAddress < 1 || i2cAddress > nbModules || i2cData.size() != 4)
        return;
    if(i2cData[0] != 0x01 && i2cData[0] != 0x02)
        return;
    FILE *f = fopen(ledLog, "a");
    fprintf(f, "module %d led %d: %d %d %d\n", i2cAddress, i2cData[0], i2cData[1], i2cData[2], i2cData[3]);
    fclose(f);
}

int SimSerial::available()
{
    int n = 0;
    ioctl(tty, FIONREAD, &n);
    return n;
}
int SimSerial::read()
{
    uint8_t c;
    return available() > 0 && ::read(tty, &c, 1) == 1 ? c : -1;
}
size_t SimSerial::readBytes(char *buffer, size_t size)
{
    size_t n = 0;
    pollfd p{tty, POLLIN, 0};
    while(n < size && poll(&p, 1, 1000) > 0) // 1 s timeout, as on the boards
    {
        ssize_t r = ::read(tty, buffer + n, size - n);
        if(r <= 0)
            break;
        n += r;
    }
    return n;
}
size_t SimSerial::write(const uint8_t *buffer, size_t size)
{
    size_t n = 0;
    while(n < size)
    {
        ssize_t w = ::write(tty, buffer + n, size - n);
        if(w <= 0)
            break;
        n += w;
    }
    return n;
}

#include SIM_SKETCH
#ifdef SIM_XIAO_ESP32S3
SimWiFi WiFi;
#endif

int main(int argc, char **argv)
{
    if(argc != 3)
        return 2;
    prctl(PR_SET_PDEATHSIG, SIGKILL); // never outlive the test
    nbModules = atoi(argv[1]);
    ledLog = argv[2];
    for(int m = 0; m < 32; m++)
        for(int r = 0; r < 128; r++) modules[m].regs[r] = m * 7 + r;

    tty = posix_openpt(O_RDWR | O_NOCTTY);
    grantpt(tty);
    unlockpt(tty);
    int keepOpen = open(ptsname(tty), O_RDWR | O_NOCTTY); // so that the host may open and close it
    termios t;
    tcgetattr(keepOpen, &t);
    cfmakeraw(&t);
    tcsetattr(keepOpen, TCSANOW, &t);
    printf("%s\n", ptsname(tty));
    fflush(stdout);

    setup();
    while(true)
    {
        loop();
        if(Serial.available() == 0 && !getenv("SIM_WIFI"))
            std::this_thread::sleep_for(std::chrono::microseconds(50));
    }
}
