#pragma once

#include "types.hpp"

#include <array>
#include <cstdint>
#include <string_view>

namespace panel
{
namespace constants
{

static constexpr auto panelService = "com.ibm.PanelApp";
static constexpr auto panelInterface = "com.ibm.panel";
static constexpr auto panelObjectPath = "/com/ibm/panel_app";

static constexpr auto pimService = "xyz.openbmc_project.Inventory.Manager";
static constexpr auto systemInvPath = "/xyz/openbmc_project/inventory/system";
static constexpr auto vsbpInterface = "com.ibm.ipzvpd.VSBP";
static constexpr auto kwdIM = "IM";

static constexpr auto panelConfigBasePath = "/usr/share/panel";

static constexpr std::string_view huygensIm = "70001000";

// List of redundant-BMC system IM values
static constexpr std::array<std::string_view, 1> redundantBmcSystemImList{
    huygensIm,
};

// Default BMC role considered at application startup for redundant BMC systems.
static constexpr auto roleUnknown = 0x40;

// Represents all BMC role bits (Active + Passive + Unknown),
// allowing the role to be ignored for single BMC systems.
static constexpr auto roleMask = 0x1C0;

static constexpr auto eventLoggingServiceName = "xyz.openbmc_project.Logging";
static constexpr auto eventLoggingObjectPath = "/xyz/openbmc_project/logging";
static constexpr auto eventLoggingInterface =
    "xyz.openbmc_project.Logging.Create";

constexpr auto positionInterface =
    "xyz.openbmc_project.Inventory.Decorator.Position";
constexpr auto positionPropertyName = "Position";

static constexpr auto bmcStateServiceName = "xyz.openbmc_project.State.BMC";
static constexpr auto bmcStateObjectPath = "/xyz/openbmc_project/state/bmc0";
static constexpr auto bmcStateInterface = "xyz.openbmc_project.State.BMC";

static constexpr auto bmcRedundancyServiceName =
    "xyz.openbmc_project.State.BMC.Redundancy";
static constexpr auto bmcRedundancyObjectPath =
    "/xyz/openbmc_project/state/bmc0";
static constexpr auto bmcRedundancyInterface =
    "xyz.openbmc_project.State.BMC.Redundancy";

static constexpr auto hostStateServiceName = "xyz.openbmc_project.State.Host";
static constexpr auto hostStateObjectPath = "/xyz/openbmc_project/state/host0";
static constexpr auto bootProgressInterface =
    "xyz.openbmc_project.State.Boot.Progress";

static constexpr auto VALUE_0 = 0;

// xyz.openbmc_project.State.BMC CurrentBMCState enum values
static constexpr auto bmcStateReady =
    "xyz.openbmc_project.State.BMC.BMCState.Ready";
static constexpr auto bmcStateNotReady =
    "xyz.openbmc_project.State.BMC.BMCState.NotReady";

// xyz.openbmc_project.State.Chassis CurrentPowerState enum values
static constexpr auto chassisPowerStateOn =
    "xyz.openbmc_project.State.Chassis.PowerState.On";
static constexpr auto chassisPowerStateOff =
    "xyz.openbmc_project.State.Chassis.PowerState.Off";

// xyz.openbmc_project.State.Boot.Progress BootProgress enum values
static constexpr auto bootProgressOsRunning =
    "xyz.openbmc_project.State.Boot.Progress.ProgressStages.OSRunning";

// xyz.openbmc_project.State.BMC.Redundancy Role enum values
static constexpr auto bmcRoleActive =
    "xyz.openbmc_project.State.BMC.Redundancy.Role.Active";
static constexpr auto bmcRolePassive =
    "xyz.openbmc_project.State.BMC.Redundancy.Role.Passive";

// BaseBIOSTable system operating mode attribute
static constexpr auto operatingModeManual = "Manual";

// D-Bus service
static constexpr auto dbusService = "org.freedesktop.DBus";
static constexpr auto dbusObjectPath = "/org/freedesktop/DBus";
static constexpr auto dbusInterface = "org.freedesktop.DBus";
} // namespace constants
} // namespace panel
