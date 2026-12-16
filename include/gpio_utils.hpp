// SPDX-License-Identifier: Apache-2.0
// SPDX-FileCopyrightText: Copyright IBM Corp.

#pragma once

#include <gpiod.hpp>
#include <sdbusplus/async/context.hpp>
#include <sdbusplus/async/server.hpp>
#include <xyz/openbmc_project/Control/ResetHold/aserver.hpp>

#include <string>

namespace concurrent_maintenance
{

class SiblingBMCReset;

template <typename Instance, typename Server>
using ResetHoldAServer =
    sdbusplus::aserver::xyz::openbmc_project::control::details::ResetHold<
        Instance, Server>;

/**
 * @brief D-Bus server for xyz.openbmc_project.Control.ResetHold on
 * /xyz/openbmc_project/control/reset_hold managing the sibling BMC reset GPIO.
 */
class SiblingBMCReset :
    public sdbusplus::async::server_t<SiblingBMCReset, ResetHoldAServer>
{
  public:
    using ResetHoldCommon =
        sdbusplus::common::xyz::openbmc_project::control::ResetHold;

    /**
     * @brief Constructor
     *
     * Registers xyz.openbmc_project.Control.ResetHold at objectPath.
     * Finds the sibling BMC reset GPIO line by name.
     *
     * @param[in] ctx - async D-Bus context
     * @param[in] objectPath - D-Bus object path
     * (/xyz/openbmc_project/control/reset_hold)
     * @param[in] lineName - GPIO line name
     *
     * @throws std::runtime_error if the GPIO line cannot be found
     */
    SiblingBMCReset(sdbusplus::async::context& ctx,
                    const std::string& objectPath, const std::string& lineName);

    SiblingBMCReset(const SiblingBMCReset&) = delete;
    SiblingBMCReset& operator=(const SiblingBMCReset&) = delete;
    SiblingBMCReset(SiblingBMCReset&&) = delete;
    SiblingBMCReset& operator=(SiblingBMCReset&&) = delete;

    /**
     * @brief Destructor
     *
     * Releases the GPIO line handle if asserted without driving the line,
     * ensuring that daemon restarts or terminations do not take the sibling
     * out of reset unexpectedly.
     */
    ~SiblingBMCReset();

    /**
     * @brief D-Bus method call handler for Hold()
     *
     * Requests the GPIO line as an output and asserts reset (drives LOW).
     * If already asserted, does nothing.
     *
     * @throws sdbusplus::xyz::openbmc_project::Common::Error::Unavailable
     *         if requesting or asserting the GPIO line fails.
     */
    void method_call(ResetHoldCommon::hold_t);

    /**
     * @brief D-Bus method call handler for Release()
     *
     * Deasserts reset (drives HIGH), sets direction to input, and releases
     * the libgpiod line request so external tools can access the line.
     *
     * @throws sdbusplus::xyz::openbmc_project::Common::Error::Unavailable
     *         if deasserting or releasing the GPIO line fails.
     */
    void method_call(ResetHoldCommon::release_t);

  private:
    /**
     * @brief Drives the reset line high and releases the GPIO line request.
     */
    void releaseLine();

    std::string lineName;
    gpiod::line line;
    bool asserted = false;
};

} // namespace concurrent_maintenance
