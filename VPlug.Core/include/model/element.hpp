#pragma once

#include "property/guid.hpp"
#include "property/uniqueid.hpp"
#include "property/elementid.hpp"
#include "property/name.hpp"
#include "category.hpp"

#include <utility>
#include <optional>

namespace vplug::core::model
{
namespace prop = ::vplug::core::model::property;

class Element
{
public:
	explicit Element(prop::Guid guid, prop::UniqueId uniqueId, 
					 prop::ElementId elementId, prop::Name name,
					 std::optional<Category> category = std::nullopt)
		: guid_(std::move(guid)),
		uniqueId_(std::move(uniqueId)),
		elementId_(std::move(elementId)),
		name_(std::move(name)),
		category_(std::move(category))
	{

	};

	const prop::Guid guid() const noexcept { return guid_; }
	const prop::UniqueId unique_id() const noexcept { return uniqueId_; }
	const prop::ElementId element_id() const noexcept { return elementId_; }
	const prop::Name& name() const noexcept { return name_; }
	const std::optional<Category>& category() const noexcept { return category_; }

private:
	prop::Guid guid_;
	prop::UniqueId uniqueId_;
	prop::ElementId elementId_;
	prop::Name name_;
	std::optional<Category> category_;
};
}