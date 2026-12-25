#pragma once

#include "property/guid.hpp"
#include "property/elementid.hpp"
#include "property/name.hpp"
#include "property/parametervalue.hpp"

#include <utility>
#include <optional>

namespace vplug::core::model
{

namespace prop = ::vplug::core::model::property;

/// Параметр, найденный у элемента или его типа. Пустое value означает отсутствие значения.
/// Если самого параметра нет, адаптер возвращает std::nullopt вместо объекта Parameter.
class Parameter
{
public:
	explicit Parameter(prop::ElementId elementId, prop::Name name,
					   std::optional<prop::Guid> guid = std::nullopt, std::optional<prop::ParameterValue> value = std::nullopt)
		: elementId_(std::move(elementId)),
		name_(std::move(name)),
		guid_(std::move(guid)),
		value_(std::move(value))
	{

	}

	const std::optional<prop::Guid>& guid() const noexcept { return guid_; }
	const prop::ElementId element_id() const noexcept { return elementId_; }
	const prop::Name& name() const noexcept { return name_; }
	const std::optional<prop::ParameterValue>& value() const noexcept { return value_; }

private:
	prop::ElementId elementId_;
	prop::Name name_;
	std::optional<prop::Guid> guid_;
	std::optional<prop::ParameterValue> value_;

};
}
