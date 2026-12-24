#pragma once

#include "error_codes.hpp"
#include "types.hpp"

#include <unistd.h>

#include <cstdint>
#include <expected>
#include <filesystem>
#include <sdbusplus/message.hpp>
#include <string>

namespace panel
{
/** @class Transport
 *
 * @brief The Transport class is to communicate with the i2c devices
 *
 * When the BMC needs to communicate with the panel microcontroller, raw i2c
 * writes are made using transport class api.
 */
class Transport
{
  public:
    /** @brief Deleted special members */
    Transport(const Transport&) = delete;
    Transport& operator=(const Transport&) = delete;
    Transport& operator=(Transport&&) = delete;
    Transport(Transport&&) = delete;

    /**
     * @brief Default constructor
     *
     * Creates a Transport instance with no device details, intended to use for
     * testing.
     */
    Transport() noexcept;

    /**
     * @brief Parameterized constructor
     *
     * Creates a Transport instance for the given i2c device.
     *
     * @param[in] devPath - i2c device path of the panel microcontroller.
     * @param[in] devAddress - i2c address of the panel microcontroller.
     * @param[in] inventoryPath - D-Bus inventory object path of the panel.
     */
    Transport(const std::filesystem::path& devPath, uint8_t devAddress,
              const sdbusplus::object_path& inventoryPath) noexcept;

    /** @brief Destructor */
    ~Transport() noexcept;

    /**
     * @brief API to set the transport key
     *
     * The transportKey boolean tells if the i2c bus is ready to use or
     * not. This method is to flip the key value to true/false based on
     * the requirement.
     *
     * @param[in] keyValue - boolean to activate/deactivate the transportKey.
     *
     * @throw exception
     */
    void setTransportKey(bool keyValue);

    /** @brief  API to setup I2C communication with panel micro controller.
     *
     * This API sets up the I2C communication with the panel micro-controller
     * device. It does so by opening the device and configuring the device as an
     * I2C slave.
     *
     * @return An object of type std::expected. On success, this encapsulates
     * void. On failure, this encapsulates an error code.
     */
    std::expected<void, error_code> panelI2CSetup() noexcept;

    /** @brief  API to write to the panel micro controller via I2C bus.
     *
     * This API does raw i2c writes of the panel commands to the panel's micro
     * controller.
     *
     * @param[in] buffer - data that needs to be sent to the panel.
     *
     * @return An object of type std::expected. On success, this encapsulates
     * void. On failure, this encapsulates an error code.
     */
    std::expected<void, error_code>
        panelI2CWrite(const types::Binary& buffer) const noexcept;

  private:
    /**
     * @brief The transportKey tells if the i2c bus is ready to use or not
     *
     * If key value is true, the transport class can be used to access the
     * i2c bus. Otherwise transport class can't be used for i2c operation.
     */
    bool transportKey = false;

    /**
     * @brief i2c device path of panel microcontroller
     *
     * This device path is used by the Transport class for communicating with
     * the panel's onboard microcontroller
     */
    const std::filesystem::path devPath{};

    /** @brief Panel device address */
    const uint8_t devAddress{0};

    /** @brief D-Bus inventory object path of the  panel */
    const sdbusplus::object_path inventoryPath{};

    /** @brief The panel's file descriptor */
    int panelFileDescriptor{-1};
};
} // namespace panel
