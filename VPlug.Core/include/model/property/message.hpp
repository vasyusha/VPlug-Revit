#pragma once

#include <stdexcept>
#include <string>
#include <utility>

namespace vplug::core::model::property
{

class Message 
{
public:
	explicit Message(std::string text) : value_(std::move(text))
	{
		if(value_.find_first_not_of(" \t\r\n") == std::string::npos)
			throw std::invalid_argument("Message cannot be empty or whitespace-only");
	}

	const std::string& value() const noexcept
	{
		return value_;
	}

private:
	std::string value_;

};
}