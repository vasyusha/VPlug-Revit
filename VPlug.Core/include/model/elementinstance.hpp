#pragma once

#include "element.hpp"
#include "property/guid.hpp"
#include "property/uniqueid.hpp"
#include "property/elementid.hpp"
#include "property/name.hpp"

#include <optional>
#include <utility>

namespace vplug::core::model
{
namespace prop = ::vplug::core::model::property;

class ElementInstance : public Element
{
public:
	using Element::Element;

	std::optional<prop::ElementId> type_id() const noexcept { return typeId_; }

	void set_type_id(std::optional<prop::ElementId> typeId) noexcept { typeId_ = typeId; }

private:
	std::optional<prop::ElementId> typeId_;
};
}

