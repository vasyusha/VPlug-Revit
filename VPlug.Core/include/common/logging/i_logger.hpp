#pragma once

#include "log_level.hpp"

#include <string_view>
#include <stdexcept>
#include <format>

namespace vplug::core::common::logging
{

class ILogger
{
public:
    virtual ~ILogger() = default;

    virtual void Log(
        LogLevel level,
        std::string_view message) = 0;

    void Info(std::string_view message)
    {
        Log(LogLevel::info, message);
    }

    void Error(std::string_view message)
    {
        Log(LogLevel::error, message);
    }

    void Error(
        std::string_view message,
        const std::exception& ex)
    {
        Log(LogLevel::error,
            std::format("{} | {}", message, ex.what()));
    }
};

}
