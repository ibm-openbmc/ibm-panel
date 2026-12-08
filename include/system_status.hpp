#pragma once

#include "state_manager.hpp"
#include "transport.hpp"
#include "types.hpp"

#include <memory>
#include <nlohmann/json.hpp>
#include <sdbusplus/asio/connection.hpp>
#include <sdbusplus/bus/match.hpp>
#include <string>
#include <vector>

namespace panel
{

/**
 * @brief Class to track the system status
 *
 * This class implements handler to listen for system parameters to
 * know the current state and operating mode of the system.
 *
 * The set of properties to listen on is driven by the system config JSON, and
 * not hard coded in this class. Each entry in the config JSON identifies a
 * dbus service, object path, interface and property. SystemStatus
 * watches these properties and hands each value to a dedicated handler
 * function for that property. The handler is responsible for converting the
 * value and updating the system status in StateManager.
 *
 * Only properties that impact the @c systemState member of StateManager are
 * listened to.
 */
class SystemStatus
{
  public:
    /** @brief Deleted special members */
    SystemStatus(const SystemStatus&) = delete;
    SystemStatus& operator=(const SystemStatus&) = delete;
    SystemStatus(const SystemStatus&&) = delete;
    SystemStatus& operator=(const SystemStatus&&) = delete;

    ~SystemStatus() = default;

    /**
     * @brief Parameterized constructor
     *
     * @param[in] connection - Dbus connection
     * @param[in,out] stateManager - StateManager object
     * @param[in,out] transport - Transport object used to communicate with the
     * LCD panel.
     * @param[in] configJson - System config JSON object
     *
     * @throw std::runtime_error
     */
    SystemStatus(std::shared_ptr<sdbusplus::asio::connection>& connection,
                 std::shared_ptr<StateManager>& stateManager,
                 std::shared_ptr<Transport>& transport,
                 const nlohmann::json& configJson) :
        connection(connection), stateManager(stateManager),
        transport(transport), sysConfigJson(configJson)
    {
        if (sysConfigJson.empty())
        {
            throw std::runtime_error("System config JSON is empty");
        }

        initialize();
    }

    /**
     * @brief Create dbus property listeners
     *
     * This API creates dbus listeners and registers callbacks for the
     * properties present on the config JSON. Calls StateManager API to update
     * the initale system status.
     *
     * Since the listeners are created by iterating over the config JSON,
     * a new dbus property can be monitored by adding it to the JSON and
     * providing a dedicated handler function for it.
     *
     * @throw exception
     */
    void initialize();

  private:
    /**
     * @brief Handle the BMC state property
     *
     * @param[in] value - Value read from D-Bus.
     */
    void handleBmcState(const types::DbusVariantType& value);

    /**
     * @brief Handle the BMC redundancy role property
     *
     * @param[in] value - Value read from D-Bus.
     */
    void handleBmcRole(const types::DbusVariantType& value);

    /**
     * @brief Handle the host BootProgress property
     *
     * @param[in] value - Value read from D-Bus.
     *
     * @throw exception
     */
    void handleBootProgress(const types::DbusVariantType& value);

    /**
     * @brief Call the StateManager API dedicated to a property
     *
     * Looks up the handler registered for @p service, @p objectPath,
     * @p interface and @p property, and calls it with @p value. Logs an error
     * if no handler matches.
     *
     * @param[in] service - D-Bus service name.
     * @param[in] objectPath - D-Bus object path.
     * @param[in] interface - D-Bus interface name.
     * @param[in] property - Property name.
     * @param[in] value - Value read from D-Bus.
     *
     * @throw exception
     */
    void dispatchProperty(const std::string& service,
                          const std::string& objectPath,
                          const std::string& interface,
                          const std::string& property,
                          const types::DbusVariantType& value);

    /**
     * @brief Create a NameOwnerChanged listener for the given D-Bus service
     *
     * Registers a signal match on the D-Bus that fires whenever the named
     * service starts or stops, and stores the created match object in the
     * class member. On callback, each property listed for this service in
     * the config JSON will be read from D-Bus and the StateManager API will be
     * invoked to update the system status, only if a property read succeeds.
     *
     * @param[in] service - D-Bus service name to watch.
     *
     * @throw std::runtime_error
     */
    void createNameOwnerChangedListener(const std::string& service);

    /**
     * @brief Callback for the NameOwnerChanged signal of a watched service
     *
     * When the service starts (non-empty new owner), looks up the service in
     * the config JSON, reads every configured property, and for each property
     * read successfully, calls the StateManager update API for it.
     *
     * @param[in] msg - NameOwnerChanged signal message.
     * @param[in] service - D-Bus service name this signal was registered for.
     *
     * @throw exception
     */
    void nameOwnerChangedCallback(sdbusplus::message_t& msg,
                                  const std::string& service);

    /**
     * @brief Check whether a D-Bus service is currently running
     *
     * @param[in] service - D-Bus service name to check.
     *
     * @return true if the service is running; false otherwise.
     *
     * @throw exception
     */
    bool isServiceRunning(const std::string& service);

    /**
     * @brief Create a property changed listener
     *
     * Registers a signal match on the bus that fires whenever any property on
     * @p interface at @p objectPath changes value, and stores the created
     * match object in the class member. The callback hands the new value of
     * each property listed in @p properties to dispatchProperty.
     *
     * @param[in] service - D-Bus service name that owns the object.
     * @param[in] objectPath - D-Bus object path to watch.
     * @param[in] interface - D-Bus interface name to watch.
     * @param[in] properties - Names of the properties to act on.
     *
     * @throw std::runtime_error
     */
    void createPropertiesChangedListener(
        const std::string& service, const std::string& objectPath,
        const std::string& interface,
        const std::vector<std::string>& properties);

    /**
     * @brief Callback for the PropertiesChanged signal
     *
     * Reads the changed properties from the signal and, for each one listed
     * in @p properties, calls dispatchProperty with the new value.
     *
     * @param[in] msg - PropertiesChanged signal message.
     * @param[in] service - D-Bus service name.
     * @param[in] objectPath - D-Bus object path.
     * @param[in] interface - D-Bus interface name.
     * @param[in] properties - Names of the properties to act on.
     *
     * @throw exception
     */
    void propertiesChangedCallback(sdbusplus::message_t& msg,
                                   const std::string& service,
                                   const std::string& objectPath,
                                   const std::string& interface,
                                   const std::vector<std::string>& properties);

    /**
     * @brief Read current D-Bus property value and store
     *
     * For each property name in @p properties, issues a D-Bus read
     * and stores the returned value in the dedicated field of @p statusInfo.
     *
     * @param[in] service - D-Bus service that owns the object.
     * @param[in] objectPath - D-Bus object path.
     * @param[in] interface - D-Bus interface name.
     * @param[in] properties - Json object containing list of property names.
     * @param[in,out] statusInfo - Structure to populate with the values read.
     *
     * @return true if at least one property was successfully read and stored in
     * the structure; false otherwise.
     *
     * @throw exception
     */
    bool readAndStorePropertyValue(const std::string& service,
                                   const std::string& objectPath,
                                   const std::string& interface,
                                   const nlohmann::json& properties,
                                   types::SystemStatusInfo& statusInfo);

    /** @brief D-Bus connection */
    std::shared_ptr<sdbusplus::asio::connection> connection;

    /** @brief StateManager object */
    std::shared_ptr<StateManager> stateManager;

    /** @brief Transport object */
    std::shared_ptr<Transport> transport;

    /** @brief System config JSON */
    const nlohmann::json& sysConfigJson;

    /** @brief NameOwnerChanged signal matches, one per watched service */
    std::vector<sdbusplus::bus::match_t> nameOwnerChangedMatches;

    /** @brief PropertiesChanged signal matches, one per object path and
     * interface pair */
    std::vector<sdbusplus::bus::match_t> propertiesChangedMatches;
};
} // namespace panel
