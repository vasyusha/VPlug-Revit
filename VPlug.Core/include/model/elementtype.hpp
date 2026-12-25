#pragma once

#include "element.hpp"
#include "property/elementid.hpp"

#include <vector>
#include <optional>
#include <utility>

namespace vplug::core::model
{
namespace prop = ::vplug::core::model::property;

class ElementType : public Element
{
public:
    using Element::Element;

    const std::optional<std::vector<prop::ElementId>>& instance_ids() const noexcept { return instance_; }

    void set_instance_ids(std::vector<prop::ElementId> ids) { instance_ = std::move(ids); }

private:
    std::optional<std::vector<prop::ElementId>> instance_;
};
}

