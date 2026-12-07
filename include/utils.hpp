#pragma once

#include "const.hpp"
#include "error_codes.hpp"
#include "types.hpp"

#include <expected>
#include <filesystem>
#include <fstream>
#include <gpiod.hpp>
#include <nlohmann/json.hpp>
#include <phosphor-logging/lg2.hpp>
#include <sdbusplus/bus.hpp>
#include <sdbusplus/exception.hpp>
#include <sstream>
#include <string>
#include <variant>

namespace panel
{
namespace utils
{
/**
 * @brief API to get error code message.
 *
 * @param[in] errCode - error code.
 *
 * @return Error message set for that error code. Otherwise empty
 * string.
 */
inline std::string getErrCodeMsg(const uint16_t& errCode) noexcept
{
    if (errorCodeMap.find(errCode) != errorCodeMap.end())
    {
        return errorCodeMap.at(errCode);
    }

    return std::format("Unknown error code [{}].", errCode);
}

/**
 * @brief An API to read property from Dbus.
 *
 * Generic helper that issues a org.freedesktop.DBus.Properties.Get call to
 * read the D-Bus property value.
 *
 * @param[in] service   - D-Bus service name.
 * @param[in] objPath   - D-Bus object path.
 * @param[in] interface - D-Bus interface name.
 * @param[in] property  - Property name.
 *
 * @return - Value read from Dbus, if success.
 *           corresponding error code is returned in failure case.
 *
 * @throw exception
 */
inline std::expected<types::DbusVariantType, error_code>
    readDbusProperty(const std::string& service, const std::string& objectPath,
                     const std::string& interface, const std::string& property)
{
    types::DbusVariantType propertyValue;

    // Mandatory fields to make a read dbus call.
    if (service.empty() || objectPath.empty() || interface.empty() ||
        property.empty())
    {
        lg2::error("One of the parameter to make Dbus read call is empty.");
        return std::unexpected(error_code::INVALID_INPUT_PARAMETER);
    }

    try
    {
        auto bus = sdbusplus::bus::new_default();
        auto method =
            bus.new_method_call(service.c_str(), objectPath.c_str(),
                                "org.freedesktop.DBus.Properties", "Get");
        method.append(interface, property);

        auto result = bus.call(method);
        result.read(propertyValue);
        return propertyValue;
    }
    catch (const std::exception& ex)
    {
        lg2::error(
            "D-Bus property read failed [{SERVICE} {PATH} {INTF} {PROP}]: "
            "{ERROR}",
            "SERVICE", service, "PATH", objectPath, "INTF", interface, "PROP",
            property, "ERROR", ex);
        return std::unexpected(error_code::DBUS_FAILURE);
    }
}

/**
 * @brief Convert a byte vector to an hex string
 *
 * Each byte is encoded as exactly two hex digits with no separator,
 * e.g. {0x50, 0x00, 0x10, 0x01} → "50001001".
 *
 * @param[in] bytes - Raw byte vector to convert.
 *
 * @return hex string on success, corresponding error code is returned on
 * failure.
 *
 * @throw exception
 */
inline std::expected<std::string, error_code>
    bytesToHexString(const types::Binary& bytes)
{
    try
    {
        std::ostringstream oss;
        oss << std::setfill('0') << std::hex;
        for (const auto& byte : bytes)
        {
            oss << std::setw(2) << static_cast<int>(byte);
        }
        return oss.str();
    }
    catch (const std::exception& ex)
    {
        lg2::error(
            "Error occured while converting to hex format, error {ERROR}",
            "ERROR", ex);
        return std::unexpected(error_code::STANDARD_EXCEPTION);
    }
}

/**
 * @brief Read the system IM keyword from D-Bus
 *
 * The API reads IM from dbus and convertes raw bytes into a printable hex
 * string.
 *
 * @return IM value as hex string, corresponding error code is returned on
 * failure.
 *
 * @throw exception
 */
inline std::expected<std::string, error_code> getSystemIm()
{
    const auto res =
        readDbusProperty(constants::pimService, constants::systemInvPath,
                         constants::vsbpInterface, constants::kwdIM);

    if (!res)
    {
        return std::unexpected(res.error());
    }
    else if (const auto imBytes = std::get_if<types::Binary>(&res.value()))
    {
        return bytesToHexString(*imBytes);
    }

    return std::unexpected(error_code::RECEIVED_INVALID_KWD_TYPE_FROM_DBUS);
}

/**
 * @brief An API to create a PEL
 *
 * This API makes synchronous call to phosphor-logging Create method.
 *
 * @param[in] errIntf - Error Interface name
 * @param[in] severity -  Severity of the event
 * @param[in] additionalData - Additional information of PEL
 *
 * @throw exception
 */
inline void createPEL(const std::string& errIntf, const std::string& severity,
                      const types::PelAdditionalData& additionalData)
{
    try
    {
        auto bus = sdbusplus::bus::new_default();
        auto method =
            bus.new_method_call(constants::eventLoggingServiceName,
                                constants::eventLoggingObjectPath,
                                constants::eventLoggingInterface, "Create");

        method.append(errIntf, severity, additionalData);
        bus.call(method);
    }
    catch (const sdbusplus::exception_t& ex)
    {
        lg2::error("PEL creation failed with an error: {ERROR}", "ERROR", ex);
    }
}

/**
 * @brief Build the panel configuration file path from an IM value.
 *
 * Constructs the path as:
 *   /usr/share/panel/panel_<im>.json
 *
 * @param[in] im - System IM value as a hex string (e.g. "70001000").
 *
 * @return Absolute path to the configuration file for that system.
 */
inline std::string getPanelConfigPath(const std::string& im) noexcept
{
    return std::string(constants::panelConfigBasePath) + "/panel_" + im +
           ".json";
}

/**
 * @brief API to parse respective JSON.
 *
 * @param[in] filePath - Path to JSON.
 *
 * @return Parsed JSON object on success; corresponding error code on
 * failure.
 *
 * @throw exception
 */
inline std::expected<nlohmann::json, error_code>
    getParsedJson(const std::string& filePath)
{
    if (filePath.empty())
    {
        return std::unexpected(error_code::INVALID_INPUT_PARAMETER);
    }

    std::error_code ec;
    if (!std::filesystem::exists(filePath, ec))
    {
        return std::unexpected(ec ? error_code::FILE_ACCESS_ERROR
                                  : error_code::FILE_NOT_FOUND);
    }

    try
    {
        std::ifstream file(filePath);
        if (!file)
        {
            return std::unexpected(error_code::FILE_ACCESS_ERROR);
        }

        return nlohmann::json::parse(file);
    }
    catch (const nlohmann::json::parse_error& ex)
    {
        lg2::error("JSON parse error while parsing {PATH}: {ERROR}", "PATH",
                   filePath, "ERROR", ex.what());
        return std::unexpected(error_code::JSON_PARSE_ERROR);
    }
    catch (const std::exception& ex)
    {
        lg2::error("Unexpected error while parsing {PATH}: {ERROR}", "PATH",
                   filePath, "ERROR", ex.what());
        return std::unexpected(error_code::STANDARD_EXCEPTION);
    }
}

/**
 * @brief Validate "gpio" details in JSON object.
 *
 * API validates whether JSON contains required tags to process GPIO
 * information.
 *
 * @param[in] configJson - JSON object for gpio.
 *
 * @return Empty on success; corresponding error code on failure.
 */
inline std::expected<void, error_code>
    validateGpioTags(const nlohmann::json& configJson) noexcept
{
    if (!configJson.is_object() || configJson.empty())
    {
        return std::unexpected(error_code::INVALID_JSON);
    }

    if (!configJson.contains("pin"))
    {
        return std::unexpected(error_code::GPIO_PIN_NOT_FOUND);
    }
    else if (!configJson["pin"].is_string() ||
             configJson["pin"].get<std::string>().empty())
    {
        return std::unexpected(error_code::INVALID_GPIO_PIN);
    }

    if (!configJson.contains("value"))
    {
        return std::unexpected(error_code::GPIO_VALUE_NOT_FOUND);
    }
    else if (!configJson["value"].is_number_integer())
    {
        return std::unexpected(error_code::INVALID_GPIO_VALUE);
    }

    return {};
}

/**
 * @brief Validate "listenOnProperties" tag in JSON configuration.
 *
 * @param[in] configJson - Parsed JSON object containing "listenOnProperties"
 * details.
 *
 * @return Empty on success; corresponding error code on failure.
 */
inline std::expected<void, error_code>
    validateListenOnPropertiesTags(const nlohmann::json& configJson) noexcept
{
    if (!configJson.is_object() || configJson.empty())
    {
        return std::unexpected(error_code::INVALID_JSON);
    }

    for (const auto& [service, objectList] : configJson.items())
    {
        if (service.empty())
        {
            return std::unexpected(error_code::INVALID_SERVICE_NAME);
        }

        if (!objectList.is_array() || objectList.empty())
        {
            return std::unexpected(error_code::INVALID_JSON);
        }

        for (const auto& objEntry : objectList)
        {
            if (!objEntry.is_object() || objEntry.empty())
            {
                return std::unexpected(error_code::INVALID_JSON);
            }

            for (const auto& [objPath, intfList] : objEntry.items())
            {
                if (objPath.empty())
                {
                    return std::unexpected(error_code::INVALID_OBJECT_PATH);
                }

                if (!intfList.is_array() || intfList.empty())
                {
                    return std::unexpected(error_code::INVALID_JSON);
                }

                for (const auto& intfEntry : intfList)
                {
                    if (!intfEntry.is_object() || intfEntry.empty())
                    {
                        return std::unexpected(error_code::INVALID_JSON);
                    }

                    if (!intfEntry.contains("interfaceName"))
                    {
                        return std::unexpected(
                            error_code::MISSING_INTERFACE_TAG);
                    }

                    if (!intfEntry["interfaceName"].is_string() ||
                        intfEntry["interfaceName"].get<std::string>().empty())
                    {
                        return std::unexpected(
                            error_code::INVALID_INTERFACE_NAME);
                    }

                    if (!intfEntry.contains("properties"))
                    {
                        return std::unexpected(
                            error_code::MISSING_PROPERTIES_TAG);
                    }

                    if (!intfEntry["properties"].is_array() ||
                        intfEntry["properties"].empty())
                    {
                        return std::unexpected(error_code::INVALID_TAG_VALUE);
                    }

                    for (const auto& property : intfEntry["properties"])
                    {
                        if (!property.is_string() ||
                            property.get<std::string>().empty())
                        {
                            return std::unexpected(
                                error_code::INVALID_PROPERTY_NAME);
                        }
                    }
                }
            }
        }
    }

    return {};
}

/**
 * @brief Validate "lcdPanel" or "basePanel" tag in JSON configuration.
 *
 * @param[in] configJson - Parsed JSON object containing "lcdPanel" or
 * "basePanel" details.
 *
 * @return Empty on success; corresponding error code on failure.
 */
inline std::expected<void, error_code>
    validatePanelTags(const nlohmann::json& configJson) noexcept
{
    if (!configJson.is_object())
    {
        return std::unexpected(error_code::INVALID_JSON);
    }

    if (!configJson.contains("devicePath"))
    {
        return std::unexpected(error_code::DEVICE_PATH_NOT_FOUND);
    }
    else if (!configJson["devicePath"].is_string() ||
             configJson["devicePath"].get<std::string>().empty())
    {
        return std::unexpected(error_code::INVALID_DEVICE_PATH);
    }

    if (!configJson.contains("deviceAddress"))
    {
        return std::unexpected(error_code::DEVICE_ADDRESS_NOT_FOUND);
    }
    else if (!configJson["deviceAddress"].is_number_integer())
    {
        return std::unexpected(error_code::INVALID_DEVICE_ADDRESS);
    }

    if (!configJson.contains("objectPath"))
    {
        return std::unexpected(error_code::OBJECT_PATH_NOT_FOUND);
    }
    else if (!configJson["objectPath"].is_string() ||
             configJson["objectPath"].get<std::string>().empty())
    {
        return std::unexpected(error_code::INVALID_OBJECT_PATH);
    }

    if (configJson.contains("listenOnPanelPresence") &&
        !configJson["listenOnPanelPresence"].is_boolean())
    {
        return std::unexpected(error_code::INVALID_TAG_VALUE);
    }

    if (configJson.contains("requiresI2cEnable") &&
        !configJson["requiresI2cEnable"].is_boolean())
    {
        return std::unexpected(error_code::INVALID_TAG_VALUE);
    }

    if (configJson.contains("gpioPresence"))
    {
        if (const auto res = validateGpioTags(configJson["gpioPresence"]); !res)
        {
            return std::unexpected(res.error());
        }
    }

    return {};
}

/**
 * @brief Validate overall panel configuration JSON.
 *
 * @param[in] configJson - Parsed JSON object.
 *
 * @return Empty on success; corresponding error code on failure.
 */
inline std::expected<void, error_code>
    validateConfigJson(const nlohmann::json& configJson) noexcept
{
    if (!configJson.is_object() || configJson.empty())
    {
        return std::unexpected(error_code::INVALID_JSON);
    }

    if (!configJson.contains("lcdPanel"))
    {
        return std::unexpected(error_code::MISSING_LCD_PANEL_TAG);
    }

    if (const auto res = validatePanelTags(configJson["lcdPanel"]); !res)
    {
        return std::unexpected(res.error());
    }

    if (!configJson.contains("listenOnProperties"))
    {
        return std::unexpected(error_code::MISSING_LISTEN_ON_PROPERTIES_TAG);
    }
    if (const auto res =
            validateListenOnPropertiesTags(configJson["listenOnProperties"]);
        !res)
    {
        return std::unexpected(res.error());
    }

    // ToDo: Validate Button input device path
    return {};
}

/**
 * @brief Read GPIO line value
 *
 * Reads the value of a specified GPIO line.
 *
 * @param[in] gpioName - Name of the GPIO line.
 *
 * @return gpio value on successful read operation, error code otherwise.
 *
 * @throw exception
 */
inline std::expected<int, error_code> readGpio(std::string_view gpioName)
{
    try
    {
        auto line = gpiod::find_line(std::string(gpioName));

        if (!line)
        {
            return std::unexpected(error_code::GPIO_PIN_NOT_FOUND);
        }

        line.request(
            {"ibm-panel GPIO Reader", gpiod::line_request::DIRECTION_INPUT, 0});

        int value = line.get_value();

        // Release the line resource
        line.release();

        return value;
    }
    catch (const std::exception& ex)
    {
        lg2::error("Exception while reading GPIO {G}: {E}", "G", gpioName, "E",
                   ex);
        return std::unexpected(error_code::DEVICE_PRESENCE_UNKNOWN);
    }
}

/**
 * @brief Determine whether the panel is physically present.
 *
 * Calls readGpio to read the GPIO pin named in the config JSON and compares
 * the result against the expected value present in the JSON object.
 *
 * @param[in] configJson - JSON object containing gpio information.
 *
 * @return true if the panel is present, false if absent, error code in case
 * of any failure while reading the panel presence.
 *
 * @throw exception
 */
inline std::expected<bool, error_code>
    readPanelPresence(const nlohmann::json& configJson)
{
    if (!configJson.contains("gpioPresence"))
    {
        return std::unexpected(error_code::MISSING_GPIO_PRESENCE_TAG);
    }

    if (const auto res = validateGpioTags(configJson["gpioPresence"]); !res)
    {
        return std::unexpected(res.error());
    }

    const auto gpioName =
        configJson["gpioPresence"].at("pin").get<std::string>();
    const auto gpioExpectedValue =
        configJson["gpioPresence"].at("value").get<int>();

    const auto res = utils::readGpio(gpioName);

    if (!res)
    {
        lg2::error("Failed to read GPIO : {G}, error: {E}", "G", gpioName, "E",
                   getErrCodeMsg(res.error()));
        return std::unexpected(res.error());
    }

    return res.value() == gpioExpectedValue;
}

/**
 * @brief Read system parameters from the BaseBIOSTable D-Bus property.
 *
 * Reads the "BaseBIOSTable" property on the BIOSConfig.Manager interface and
 * extracts the following BIOS attributes into a typed tuple:
 *   - pvm_os_boot_type          → (index 0)
 *   - pvm_system_operating_mode → (index 1)
 *   - pvm_hmc_managed           → (index 2)
 *   - hb_hyp_switch             → (index 3)
 *
 * @return Populated BiosParams tuple on success; corresponding
 * error code on failure.
 */
inline std::expected<types::BiosParams, error_code>
    readSystemParametersFromBiosTable() noexcept
{
    // ToDo: Read BaseBIOSTable from D-Bus and extract system parameters.
    return std::unexpected(error_code::DBUS_FAILURE);
}

/**
 * @brief API to get the unique connection name owning a D-Bus service.
 *
 * @param[in] service - Well-known D-Bus service name, e.g.
 * "xyz.openbmc_project.State.BMC".
 *
 * @return Unique connection name (e.g. ":1.42") of the service owner on
 * success; corresponding error code on failure.
 */
inline std::expected<std::string, error_code>
    getNameOwner(const std::string& service)
{
    if (service.empty())
    {
        return std::unexpected(error_code::INVALID_INPUT_PARAMETER);
    }

    try
    {
        auto bus = sdbusplus::bus::new_default();
        auto method = bus.new_method_call(
            constants::dbusService, constants::dbusObjectPath,
            constants::dbusInterface, "GetNameOwner");
        method.append(service);

        auto result = bus.call(method);
        return result.unpack<std::string>();
    }
    catch (const std::exception& ex)
    {
        lg2::error("Failed to get name owner of service [{SRV}]: {ERROR}",
                   "SRV", service, "ERROR", ex);
        return std::unexpected(error_code::DBUS_FAILURE);
    }
}

} // namespace utils
} // namespace panel
