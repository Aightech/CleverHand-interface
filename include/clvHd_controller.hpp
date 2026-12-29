#ifndef CLVHDCONTROLLER_H
#define CLVHDCONTROLLER_H

#include <algorithm>
#include <cmath>
#include <cstring>
#include <iostream> // std::cout, std::endl
#include <string>
#include <vector>

#include <stdint.h> // uint8_t, uint16_t, uint32_t, uint64_t
#include <stdio.h>  // Standard input/output definitions

#include "clvHd_module.hpp" // Module class
#include "strANSIseq.hpp"

#define CLVHD_PACKET_SIZE 6
#define CLVHD_BUFFER_SIZE 1024
#define CLVHD_MAX_REPLY 255 // the size of a reply is sent as one byte

namespace ClvHd
{

/**
 * @brief The CleverHand Controller board class
 * @author Alexis Devillard
 * @date 2022
 */
class Controller : virtual public ESC::CLI
{
    // using clk = std::chrono::system_clock;
    // using sec = std::chrono::duration<double>;

    public:
    Controller(int verbose = -1) : ESC::CLI(verbose, "ClvHd-Controller") {};
    virtual ~Controller() {};

    /**
     * @brief setup Address the modules.
     * @return int Number of modules found, -1 if the controller board did not answer.
     */
    virtual int
    setup() = 0;

    virtual void
    stream(uint32_t mask_id,
           uint8_t n_cmd,
           uint8_t *cmd,
           uint8_t size,
           uint32_t period_us = 1000) = 0;

    int
    readCmd(uint8_t id,
            uint8_t n_cmd,
            uint8_t *cmd,
            uint8_t size,
            const void *buff,
            uint64_t *timestamp = nullptr)
    {
        return readCmd_multi(((uint32_t)1) << id, n_cmd, cmd, size, buff,
                             timestamp);
    };

    /**
     * @brief readReg_multi read size byte to the modules given by the mask_id.
     *
     * @param mask_id Mask of the modules to read from.
     * @param n_cmd Number of bytes of the read command.
     * @param cmd Read command to send to the module.
     * @param size Number of bytes to read.
     * @param buff Buffer to store the data.
     * @return int Number of bytes read.
     */
    virtual int
    readCmd_multi(uint32_t mask_id,
                  uint8_t n_cmd,
                  uint8_t *cmd,
                  uint8_t size,
                  const void *buff,
                  uint64_t *timestamp = nullptr) = 0;

    /**
     * @brief writeReg write size byte to the module with the given id.
     *
     * @param id Id of the module to write to.
     * @param n_cmd Number of bytes of the write command.
     * @param cmd Write command to send to the module.
     * @param size Number of bytes to write.
     * @param data Data to write.
     * @return int Number of bytes written.
     */
    int
    writeCmd(uint8_t id,
             uint8_t n_cmd,
             uint8_t *cmd,
             uint8_t size = 0,
             const void *data = nullptr)
    {
        return writeCmd_multi(((uint32_t)1) << id, n_cmd, cmd, size, data);
    };

    /**
     * @brief writeReg_multi write size byte to the modules given by the mask_id.
     *
     * @param mask_id Mask of the modules to write to.
     * @param n_cmd Number of bytes of the write command.
     * @param cmd Write command to send to the module.
     * @param size Number of bytes to write.
     * @param data Data to write.
     * @return int Number of bytes written.
     */
    virtual int
    writeCmd_multi(uint32_t mask_id,
                   uint8_t n_cmd,
                   uint8_t *cmd,
                   uint8_t size = 0,
                   const void *data = nullptr) = 0;

    virtual void
    setRGB(int id_module, RGBColor &color) = 0;

    /**
     * @brief Get the version of the controller board.
     * @return The version of the controller board as a std::string. If an empty string is returned, an error occured.
     */
    std::string
    getVersion(uint8_t *major = nullptr, uint8_t *minor = nullptr);

    operator std::string() const { return "Controller board"; };

    protected:
    /**
     * @brief splitMask Split the modules of a mask in groups whose replies fit in CLVHD_MAX_REPLY bytes.
     *
     * @param mask_id Mask of the modules to read from.
     * @param size Number of bytes to read from each module.
     * @return std::vector<uint32_t> One mask per request, lowest modules first.
     */
    static std::vector<uint32_t>
    splitMask(uint32_t mask_id, uint8_t size)
    {
        const int max_modules = size > 0 ? CLVHD_MAX_REPLY / size : 32;
        std::vector<uint32_t> masks(1, 0);
        int nb = 0;
        for(int i = 0; i < 32; i++)
        {
            if(!(mask_id & ((uint32_t)1 << i)))
                continue;
            if(nb == max_modules)
            {
                masks.push_back(0);
                nb = 0;
            }
            masks.back() |= (uint32_t)1 << i;
            nb++;
        }
        return masks;
    };

    /**
     * @brief rgbRequests Requests that set the LEDs of a module.
     *
     * @param id_module Index of the module, from 0. Its I2C address is its position on the bus, from 1.
     * @param color Colour of the first and, if given, the second LED.
     * @return std::vector<uint8_t> 6 bytes per LED: 'i', address, register (1: first LED, 2: second LED), r, g, b.
     */
    static std::vector<uint8_t>
    rgbRequests(int id_module, const RGBColor &color)
    {
        std::vector<uint8_t> msg;
        const size_t nb = std::min({color.red.size(), color.green.size(),
                                    color.blue.size(), (size_t)2});
        for(size_t i = 0; i < nb; i++)
            msg.insert(msg.end(),
                       {'i', (uint8_t)(id_module + 1), (uint8_t)(i + 1),
                        color.red[i], color.green[i], color.blue[i]});
        return msg;
    };
};
} // namespace ClvHd
#endif
