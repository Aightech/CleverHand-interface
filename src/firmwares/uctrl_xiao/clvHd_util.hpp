#ifndef _CLVHD_UTIL_HPP_
#define _CLVHD_UTIL_HPP_


#include <SPI.h>
#include <Wire.h>

#define READ 0b10000000
#define WRITE 0b00000000
#define REG_MASK 0b01111111

// Address lines A0..A4, by XIAO pin name so that any XIAO works (raw GPIO numbers differ between them).
// S_XIAO v1.1, jumpers in their default position: 5 lines, up to 31 modules.
//   JP1 on 2-3 (D6 = IO2):           {D0, D1, D2, D3}
//   JP2 on 2-3 (D3 = Sync), or v1.0: {D0, D1, D2}
#ifndef CLVHD_ADDRESS_PINS
#define CLVHD_ADDRESS_PINS {D0, D1, D2, D3, D6}
#endif

// SPI clock. 2 MHz is the value used so far; reading 13 ADS1293 at 1 kHz needs more
// (17 bytes each = 0.88 ms per sample at 2 MHz). Raise it once checked on the full cable.
#ifndef CLVHD_SPI_HZ
#define CLVHD_SPI_HZ 2000000
#endif

//class used to unify the different functions used to interact with the EMG modules
class ClvHd
{
    public:
    // Initialise the SPI bus and the selction pins
    ClvHd() {};
    ~ClvHd() {};

    void
    begin()
    {
        SPI.begin();
        SPI.beginTransaction(SPISettings(CLVHD_SPI_HZ, MSBFIRST, SPI_MODE0));
        for(unsigned i = 0; i < m_nbAddPins; i++) pinMode(m_addPins[i], OUTPUT);
        selectBrd(0xff);
        pinMode(m_availPin, INPUT_PULLUP);
        pinMode(m_clkPin, OUTPUT); //CLK
        pinMode(m_outPin, OUTPUT); //pull LOW to stop counting
        digitalWrite(m_outPin, LOW);
        digitalWrite(m_clkPin, LOW);

        this->m_nbModule = 0;
    };

    /**
     * @brief Initialise the modules and return the number of module found.
     *
     * @return uint8_t number of module found
     */
    uint8_t
    initModules()
    {
        if(initialized)
            return this->m_nbModule;

        int width = 1;
        //send pulse as long as the m_availPin is pulled high by a unaddressed module
        while(digitalRead(m_availPin) == 0)
        {
            digitalWrite(m_clkPin, HIGH);
            delayMicroseconds(1);
            digitalWrite(m_clkPin, LOW);
            delayMicroseconds(1);
            this->m_nbModule++;
            delay(width);
        }
        //init i2c
        Wire.begin();
        initialized = true;
        return this->m_nbModule;
    }

    /**
     * @brief Select the module by activating the coreponding address pins.
     *
     * @param id Address of the module to select (0 to 32)
     */
    void
    selectBrd(uint8_t id)
    {
        for(unsigned i = 0; i < m_nbAddPins; i++)
            digitalWrite(m_addPins[i], (id >> i) & 1);
    }

    /**
     * @brief Read n uint8_ts starting from the reg address of the module coreponding to id.
     *
     * @param n_cmd Number of uint8_ts to read from the module
     * @param cmd Array of uint8_ts to send to the module
     * @param val Array of uint8_ts to store the read values
     * @param n Number of uint8_ts to read from the module
     * @param id Address of the module to read from (0 to 32)
     */
    void
    readCmd(
        uint8_t n_cmd, uint8_t cmd[], uint8_t n, uint8_t val[], uint8_t id = 15)
    {
        selectBrd(id);
        for(unsigned i = 0; i < n_cmd; i++) SPI.transfer(cmd[i]);
        for(unsigned i = 0; i < n; i++) *(val + i) = SPI.transfer(0x00);
        selectBrd(0x00);
    }

    /**
     * @brief Write n uint8_t to the reg ad the module coreponding to id.
     *
     * @param n_cmd Number of uint8_ts to write to the module
     * @param cmd Array of uint8_ts to send to the module
     * @param n Number of uint8_ts to write to the module
     * @param val Array of uint8_ts to write to the module
     * @param id Address of the module to write to (0 to 32)
     */
    void
    writeCmd(
        uint8_t n_cmd, uint8_t cmd[], uint8_t n, uint8_t val[], uint8_t id = 15)
    {
        selectBrd(id);
        for(unsigned i = 0; i < n_cmd; i++) SPI.transfer(cmd[i]);
        for(unsigned i = 0; i < n; i++) SPI.transfer(val[i]);
        selectBrd(0x00);
    }

    uint8_t
    nbModules()
    {
        return m_nbModule;
    }

    private:
    bool initialized = false;
    static constexpr int m_addPins[] = CLVHD_ADDRESS_PINS;
    static constexpr unsigned m_nbAddPins = sizeof(m_addPins) / sizeof(m_addPins[0]);
    int m_nbModule = 0;
    int m_availPin = D4;// SDA
    int m_clkPin = D5;// SCL
    int m_outPin = D7;// io1_serial
};

#endif // _CLVHD_UTIL_HPP_