// End-to-end protocol tests: the host library talks to a real controller sketch (see sim.cpp).
//   test_protocol <sim executable> <test name>
#include "clvHd.hpp"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <sstream>
#include <thread>

#define CHECK(cond)                                                       \
    if(!(cond))                                                           \
    {                                                                     \
        printf("FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond);          \
        fflush(stdout);                                                   \
        _exit(1);                                                         \
    }

static std::string sim, ledLog;

// Start the sketch with n modules and return its serial port
static std::string
startSketch(int n)
{
    char name[] = "/tmp/clvhd_led_XXXXXX";
    close(mkstemp(name));
    ledLog = name;
    FILE *f = popen(("exec " + sim + " " + std::to_string(n) + " " + ledLog).c_str(), "r");
    char path[128];
    CHECK(f != nullptr && fscanf(f, "%127s", path) == 1);
    return path;
}

static std::string
ledsSeenByModules()
{
    std::stringstream s;
    s << std::ifstream(ledLog).rdbuf();
    return s.str();
}

// Register r of the module with index i (bus address i + 1), as filled by the simulator
static uint8_t
expected(int i, int r)
{
    return (i + 1) * 7 + r;
}

static void
checkRead(ClvHd::Controller &c, uint32_t mask, uint8_t reg, uint8_t size)
{
    uint8_t cmd = 0x80 | reg;
    std::vector<uint8_t> buff(32 * size, 0xEE);
    int nb = __builtin_popcount(mask);
    int n = c.readCmd_multi(mask, 1, &cmd, size, buff.data());
    if(n != nb * size)
        printf("read %d bytes instead of %d\n", n, nb * size);
    CHECK(n == nb * size);
    int k = 0;
    for(int i = 0; i < 32; i++)
        if(mask >> i & 1)
        {
            for(int j = 0; j < size; j++) CHECK(buff[k * size + j] == expected(i, reg + j));
            k++;
        }
}

static uint32_t
all(int n)
{
    return (uint32_t)((1ull << n) - 1);
}

static ClvHd::SerialController *
connectSerial(int nbModules)
{
    auto *c = new ClvHd::SerialController();
    c->open(startSketch(nbModules).c_str());
    CHECK(c->setup() == nbModules);
    return c;
}

static ClvHd::WifiController *
connectWifi(int nbModules)
{
    setenv("SIM_WIFI", "1", 1);
    auto *c = new ClvHd::WifiController();
    c->start();
    startSketch(nbModules);
    for(int i = 0; i < 500 && c->nbClients() < 1; i++) std::this_thread::sleep_for(std::chrono::milliseconds(10));
    CHECK(c->nbClients() == 1);
    CHECK(c->setup() == nbModules);
    return c;
}

static void
checkLeds(ClvHd::Controller &c, void (*sync)(ClvHd::Controller &))
{
    ClvHd::RGBColor two{{10, 40}, {20, 50}, {30, 60}};
    c.setRGB(1, two); // second module
    ClvHd::RGBColor one{{1}, {2}, {3}};
    c.setRGB(0, one);
    ClvHd::RGBColor none;
    c.setRGB(0, none); // nothing to set, must not crash
    sync(c);
    CHECK(ledsSeenByModules() == "module 2 led 1: 10 20 30\n"
                                 "module 2 led 2: 40 50 60\n"
                                 "module 1 led 1: 1 2 3\n");
}

static void
syncByReading(ClvHd::Controller &c)
{
    checkRead(c, 1, 0, 1); // the sketch handles commands in order
}

static std::map<std::string, void (*)()> tests = {
    {"setup_counts_modules", [] { connectSerial(4); }},
    {"connection_test", [] { CHECK(connectSerial(2)->test_connection()); }},
    {"read_and_write",
     [] {
         auto *c = connectSerial(4);
         checkRead(*c, 0b0110, 0x10, 16); // bit i of the mask = module at bus address i + 1
         uint8_t cmd = 0x20, val[2] = {0xAB, 0xCD}, got[2], rd = 0xA0;
         c->writeCmd(2, 1, &cmd, 2, val);
         CHECK(c->readCmd(2, 1, &rd, 2, got) == 2);
         CHECK(got[0] == 0xAB && got[1] == 0xCD);
     }},
    {"set_led_colours", [] { checkLeds(*connectSerial(2), syncByReading); }},
    {"read_15_modules", [] { checkRead(*connectSerial(15), all(15), 0x30, 16); }},
    {"read_16_modules", [] { checkRead(*connectSerial(16), all(16), 0x30, 16); }},
    {"read_31_modules",
     [] {
         auto *c = connectSerial(31);
         checkRead(*c, all(31), 0x30, 16);
         checkRead(*c, 0x55555555 & all(31), 0x30, 16);
         checkRead(*c, all(31), 0x00, 100);
         checkRead(*c, 0b1, 0x02, 3); // the next command still works
     }},
    {"failed_setup_adds_no_module",
     [] {
         auto *device = new ClvHd::Device();
         device->controller = new ClvHd::SerialController(); // not connected
         int n = device->setup();
         if(n != -1)
             printf("setup returned %d, %zu modules added\n", n, device->modules.size());
         CHECK(n == -1);
         CHECK(device->modules.empty());
     }},
    {"wifi_set_led_colours", [] { checkLeds(*connectWifi(2), syncByReading); }},
    {"wifi_read_31_modules", [] { checkRead(*connectWifi(31), all(31), 0x30, 16); }},
    {"wifi_commands_work_after_stream",
     [] {
         auto *c = connectWifi(3);
         uint8_t cmd = 0x80 | 0x30;
         c->stream(all(3), 1, &cmd, 16);
         for(int i = 0; i < 20; i++) checkRead(*c, all(3), 0x30, 16);
         c->stream(all(3), 1, &cmd, 0); // what EMG_ADS1293Pack::stop_streaming() does
         checkRead(*c, 0b101, 0x05, 4);
         c->stream(all(3), 1, &cmd, 16);
         checkRead(*c, all(3), 0x30, 16);
         CHECK(c->setup() == 3); // setup() stops the stream itself
         checkRead(*c, 0b010, 0x07, 9);
     }},
    {"wifi_stream_31_modules",
     [] {
         auto *c = connectWifi(31);
         uint8_t cmd = 0x80 | 0x30;
         c->stream(all(31), 1, &cmd, 16, 2000);
         for(int i = 0; i < 20; i++) checkRead(*c, all(31), 0x30, 16);
         c->stop_stream();
         checkRead(*c, 0b1, 0x05, 4);
     }},
};

int
main(int argc, char **argv)
{
    if(argc != 3 || !tests.count(argv[2]))
        return 2;
    sim = argv[1];
    tests[argv[2]]();
    printf("ok\n");
    fflush(stdout);
    if(!ledLog.empty())
        unlink(ledLog.c_str());
    _exit(0); // the simulator dies with this process
}
