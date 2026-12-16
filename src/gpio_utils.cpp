// SPDX-License-Identifier: Apache-2.0
// SPDX-FileCopyrightText: Copyright IBM Corp.

#include "gpio_utils.hpp"

#include <gpiod.hpp>
#include <phosphor-logging/lg2.hpp>
#include <xyz/openbmc_project/Common/error.hpp>

#include <exception>
#include <stdexcept>
#include <string>

namespace concurrent_maintenance
{

constexpr int resetAsserted = 0;
constexpr int resetDeasserted = 1;

SiblingBMCReset::SiblingBMCReset(sdbusplus::async::context& ctx,
                                 const std::string& objectPath,
                                 const std::string& lineName) :
    sdbusplus::async::server_t<SiblingBMCReset, ResetHoldAServer>(
        ctx, objectPath.c_str()),
    lineName(lineName), line(gpiod::find_line(lineName))
{
    if (!line)
    {
        lg2::error("Could not find sibling BMC reset GPIO: {LINE}", "LINE",
                   lineName);
        throw std::runtime_error("Could not find line: " + lineName);
    }

    this->emit_added();
}

void SiblingBMCReset::method_call(ResetHoldCommon::hold_t)
{
    if (asserted)
    {
        lg2::info("Sibling BMC reset already asserted: {LINE}", "LINE",
                  lineName);
        return;
    }

    try
    {
        line.request({"ibm-concurrent-maintenance",
                      gpiod::line_request::DIRECTION_OUTPUT, 0},
                     resetAsserted);
        asserted = true;
        lg2::info("Driving sibling BMC reset line low: {LINE}", "LINE",
                  lineName);
    }
    catch (const std::exception& e)
    {
        lg2::error("Failed to assert reset on {LINE}: {ERR}", "LINE", lineName,
                   "ERR", e);
        throw sdbusplus::xyz::openbmc_project::Common::Error::Unavailable();
    }
}

void SiblingBMCReset::releaseLine()
{
    if (!asserted)
    {
        lg2::info("Sibling BMC reset not asserted, nothing to do: {LINE}",
                  "LINE", lineName);
        return;
    }

    try
    {
        line.set_value(resetDeasserted);
        line.set_direction_input();
        line.release();
        asserted = false;
        lg2::info("Driving sibling BMC reset line high: {LINE}", "LINE",
                  lineName);
    }
    catch (const std::exception& e)
    {
        lg2::error("Failed to release reset on {LINE}: {ERR}", "LINE", lineName,
                   "ERR", e);
        throw sdbusplus::xyz::openbmc_project::Common::Error::Unavailable();
    }
}

void SiblingBMCReset::method_call(ResetHoldCommon::release_t)
{
    releaseLine();
}

SiblingBMCReset::~SiblingBMCReset()
{
    try
    {
        if (asserted)
        {
            line.release();
        }
    }
    catch (const std::exception& e)
    {
        lg2::error("Failed to release sibling BMC reset GPIO in dtor: {ERR}",
                   "ERR", e);
    }
}

} // namespace concurrent_maintenance
