#pragma once

#include <array>
#include <charconv>
#include <cstdint>
#include <regex>
#include <stdexcept>
#include <string_view>
#include <string>

namespace vplug::core::model::property
{
/// 8-4-4-4-12-8
class UniqueId
{
public:
	explicit UniqueId(std::string_view text)
	{
		static const std::regex pattern
		{
			R"([0-9A-Fa-f]{8}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{12}-[0-9A-Fa-f]{8})"
		};

		if(text.size() != 45 || !std::regex_match(text.begin(), text.end(), pattern))
		{
			throw std::invalid_argument("Invalid UniqueId format");
		}

		const char* pos = text.data();
		for(auto& byte : value_)
		{
			if(*pos == '-')
				++pos;

			std::from_chars(pos, pos + 2, byte, 16);
			pos += 2;
		}
	}

	const std::array<std::uint8_t, 20>& bytes() const noexcept
	{
		return value_;
	}

	bool operator==(const UniqueId& other) const noexcept
	{
		return value_ == other.value_;
	}

	std::string to_string() const
	{
		constexpr char hex[] = "0123456789abcdef";

		std::string result;
		result.reserve(45);

		for(std::size_t i = 0; i < value_.size(); ++i)
		{
			if(i == 4 || i == 6 || i == 8 || i == 10 || i == 16)
				result += '-';

			const auto byte = value_[i];
			result += hex[byte >> 4];
			result += hex[byte & 0x0F];
		}

		return result;
	}

private:
	std::array<std::uint8_t, 20> value_{};
};
}
