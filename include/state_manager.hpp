#pragma once

#include "transport.hpp"
#include "types.hpp"

#include <memory>
#include <string>

namespace panel
{

/** @class StateManager
 *
 *  @brief State handler for the Op-Panel
 *
 *  Holds panel state information and tracks the current active functionality
 *  at which the panel is operating.
 */
class StateManager
{
  public:
    /** @brief Deleted special members */
    StateManager(const StateManager&) = delete;
    StateManager& operator=(const StateManager&) = delete;
    StateManager(StateManager&&) = delete;
    StateManager& operator=(StateManager&&) = delete;

    ~StateManager() = default;

    /**
     * @brief Parameterized constructor
     *
     * @param[in] transport - Transport object used to communicate with the
     * panel.
     * @param[in] defaultRole - Default role of the system.
     *
     * @note @p defaultRole initialises systemState to `constants::roleUnknown`
     * (Unknown role — when BMC role is not yet determined) for redundant-BMC
     * systems, or `constants::roleMask` used for ignoring role in single BMC
     * systems where the BMC role is not applicable, so the function is always
     * enabled/disabled based solely on other state bits.
     *
     * @throws std::runtime_error
     */
    StateManager(std::shared_ptr<Transport> transport,
                 types::RoleType defaultRole) :
        transport(transport), systemState(defaultRole)
    {
        if (!transport)
        {
            throw std::runtime_error("Transport pointer is null");
        }

        initPanelState();
    }

    /**
     * @brief Update the system state bitmask from the values read
     *
     * Only the fields of @p statusInfo that hold a value are applied; the bits
     * corresponding to fields that are std::nullopt are left unchanged.
     * Each function in @ref panelFunctions will be enabled or disabled based
     * on the updated systemState.
     *
     * @param[in] statusInfo - System status information read from D-Bus.
     */
    void applySystemStatusInfo(
        const types::SystemStatusInfo& statusInfo) noexcept;

    /**
     * @brief Update the BMC state in systemState and refresh function statuses
     *
     * Applies the changed BMC state to systemState and updates panel function
     * enable/disable states based on the updated systemState.
     *
     * @param[in] bmcState - Current BMC state read from D-Bus.
     */
    void updateBmcState(const std::string& bmcState) noexcept;

    /**
     * @brief Update the BMC role bit in the system state
     *
     * Updates the BMC role bit in systemState from the received role value and
     * updates panel function enable/disable states based on the updated BMC
     * role.
     *
     * @param[in] role - BMC role value as read from D-Bus.
     */
    void updateBmcRole(const std::string& role) noexcept;

    /**
     * @brief Update the PHYP runtime bit on a BootProgress change
     *
     * Applies the boot progress to systemState and updates panel function
     * enable/disable states based on the updated systemState.
     *
     * @param[in] bootProgress - Current boot progress stage read from D-Bus.
     */
    void updateBootProgress(const std::string& bootProgress) noexcept;

  private:
    /**
     * @brief Update the BMC standby bit in systemState.
     *
     * Sets BMC STANDBY state when @p bmcState indicates the BMC is
     * ready; clears it only when the BMC is not ready. Any other
     * state leaves the bit unchanged.
     *
     * @param[in] bmcState - Current BMC state.
     *
     * @return true if systemState changed, false otherwise.
     */
    bool setBmcState(const std::string& bmcState) noexcept;

    /**
     * @brief Update the power state bit in systemState.
     *
     * Sets the power state bit when @p powerState indicates the chassis
     * power is On; clears it when it is Off. Other values leave the bit
     * unchanged.
     *
     * @param[in] powerState - Current chassis power state.
     *
     * @return true if systemState changed, false otherwise.
     */
    bool setPowerState(const std::string& powerState) noexcept;

    /**
     * @brief Update the PHYP runtime bit in systemState.
     *
     * Sets the PHYP runtime bit when @p bootProgress indicates the OS is
     * running; clears it otherwise.
     *
     * @param[in] bootProgress - Current boot progress stage.
     *
     * @return true if systemState changed, false otherwise.
     */
    bool setBootProgress(const std::string& bootProgress) noexcept;

    /**
     * @brief Update the BMC role bits in systemState.
     *
     * Clears Active, Passive and Unknown role bits then sets the bit that
     * corresponds to @p bmcRole. An empty @p bmcRole is ignored and the
     * role bits are left unchanged.
     *
     * @param[in] bmcRole - Current BMC role.
     *
     * @return true if systemState changed, false otherwise.
     */
    bool setBmcRole(const std::string& bmcRole) noexcept;

    /**
     * @brief Enable or disable each panel function based on systemState.
     *
     * Iterates @ref panelFunctions and sets functionActiveState for each
     * entry: a function whose functionEnableMask is non-zero is active only
     * when every required bit (combined with functionEnabledByPhyp) is set
     * in systemState.
     */
    void updateFunctionStatus() noexcept;

    /**
     * @brief Update the operating mode bit in systemState.
     *
     * Sets the manual mode bit when @p operatingMode indicates the system is
     * in Manual mode; clears it otherwise.
     *
     * @param[in] operatingMode - Current system operating mode.
     *
     * @return true if systemState changed, false otherwise.
     */
    bool setOperatingMode(const std::string& operatingMode) noexcept;

    /**
     * @brief Initializes panel state members to their default values
     *
     * Populates @ref panelFunctions from the static functionality list,
     * sets @ref panelCurState to INITIAL_STATE, seeds @ref panelCurSubStates
     * with its initial and invalid sentinel values.
     */
    void initPanelState() noexcept;

    /** @brief Shared pointer to the Transport object */
    std::shared_ptr<Transport> transport;

    /**
     * @brief Stores information related to a particular functionality
     *
     * It will carry information like function number, its
     * subrange etc. It will also store active state of a functionality at a
     * given point of time during execution.
     */
    struct PanelFunctionality
    {
        types::FunctionNumber functionNumber =
            0; /**< Serial number of the function. */
        bool functionActiveState =
            false;                /**< true if enabled, false if disabled. */
        std::string debouceSrc{}; /**< Debounce source string. */
        types::FunctionNumber subFunctionUpperRange; /**< Upper bound of the
                                                        sub-function range. */
        types::FunctionMask functionEnableMask =
            0x00; /**< Bitmask of conditions required to enable this function.
                   */
        types::FunctionMask functionEnabledByPhyp =
            0x00; /**< Non-zero if this function requires enabling by PHYP. */
    };

    /** @brief List of all functions provided by the panel */
    std::vector<PanelFunctionality> panelFunctions;

    /** @brief Current state of the panel
     *
     *  Stores the index into @ref panelFunctions whose function number
     *  represents the current active functionality.
     */
    types::Byte panelCurState;

    /** @brief Current sub-state stack
     *
     *  Each index corresponds to a nesting level of the sub-state hierarchy.
     */
    types::FunctionalityList panelCurSubStates;

    /**
     * @brief System state bitmask controlling panel functions.
     *
     * Each bit represents the state of a particular module or condition.
     * Bit layout (Big Endian):
     *  - Bit 0 : Reserved. PHYP enable bit set in the function structure.
     *  - Bit 1 : Operation mode — Normal(0) / Manual(1)
     *  - Bit 2 : Power state — Off(0) / On(1)
     *  - Bit 3 : PHYP runtime — No(0) / Yes(1)
     *  - Bit 4 : CE mode — No(0) / Yes(1)
     *  - Bit 5 : BMC standby — Not ready(0) / Ready(1)
     *  - Bit 6 : Unknow mode — BMC role is not yet determined.
     *  - Bit 7 : Passive mode — BMC role is Passive.
     *  - Bit 8 : Active mode — BMC role is Active.
     *  - Bits 9-15 : Reserved
     *
     * @note Bits 6-8 are only applicable on redundant-BMC systems. For single
     * BMC system role is not applicable.
     */
    types::systemStateType systemState = 0;
}; // class StateManager

} // namespace panel
