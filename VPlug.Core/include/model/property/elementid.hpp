#pragma once

#include <cstdint>
#include <stdexcept>

namespace vplug::core::model::property
{
class ElementId
{
public:
	explicit ElementId(std::int64_t value) : value_(value)
	{
		if (value == -1)
			throw std::invalid_argument("InvalidElementId (-1)");
	}

	std::int64_t value() const noexcept
	{
		return value_;
	}

	bool operator==(const ElementId&) const = default;

private:
	std::int64_t value_;
};
}