#pragma once

#include "elementid.hpp"
#include <cstdint>
#include <string>
#include <variant>

namespace vplug::core::model::property
{
using ParameterValue = std::variant<
    std::int32_t,
    double,
    std::string,
    ElementId
>;
}