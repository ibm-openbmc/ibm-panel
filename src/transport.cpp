#include "transport.hpp"

#include "const.hpp"

#include <phosphor-logging/lg2.hpp>

namespace panel
{

Transport::Transport() noexcept
{
}

Transport::Transport(const std::filesystem::path& devPath,
                     uint8_t devAddress) noexcept :
    devPath(devPath), devAddress(devAddress)
{
}

Transport::~Transport() noexcept
{
}

void Transport::setTransportKey(bool keyValue)
{
    transportKey = keyValue;

    lg2::info("Transport Key is set to [{VALUE}]", "VALUE", keyValue);

    /**
     * ToDo:
     * When setting key to true
     * 1. Do Panel microcontroller Firmware update if required
     * 2. Reset the panel and do the configuration
     */
}

std::expected<void, error_code> Transport::panelI2CSetup() noexcept
{
    try
    {
        /*  @todo:
            - validate devPath and devAddress class members, return error code
           if empty
            - open the device
            - configure the device as an i2c slave
            - log any failures
        */
    }
    catch (const std::exception& ex)
    {
        lg2::error("i2c write operation failed. Error: {ERROR}", "ERROR",
                   ex.what());
        return std::unexpected(error_code::STANDARD_EXCEPTION);
    }
    return {};
}

std::expected<void, error_code> Transport::panelI2CWrite(
    [[maybe_unused]] const types::Binary& buffer) const noexcept
{
    try
    {
        /*  @todo:
            - check if transportKey is set to true, else return error code
            - check if the given buffer has any data, if no, return error
           code
            - write the input buffer to the device, log any failures
            - incase of any transient write failures, re-try writing to the
           device
        */
    }
    catch (const std::exception& ex)
    {
        lg2::error("i2c write operation failed. Error: {ERROR}", "ERROR",
                   ex.what());
        return std::unexpected(error_code::STANDARD_EXCEPTION);
    }
    return {};
}

} // namespace panel
