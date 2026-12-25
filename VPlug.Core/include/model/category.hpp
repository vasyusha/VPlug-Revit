#pragma once

#include "property/elementid.hpp"
#include "property/name.hpp"

namespace vplug::core::model
{
namespace prop = ::vplug::core::model::property;
struct Category
{
    prop::ElementId id;
    prop::Name name;
};
}