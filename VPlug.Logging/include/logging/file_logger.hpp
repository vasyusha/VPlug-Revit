#pragma once

#include "common/logging/i_logger.hpp"

#include <filesystem>
#include <fstream>
#include <mutex>
#include <string_view>

namespace vplug::logging
{

using core::common::logging::ILogger;
using core::common::logging::LogLevel;

class FileLogger final : public ILogger
{
private:
    // Один экземпляр синхронизирует запись всех использующих его потоков.
    std::mutex mutex_;
    std::filesystem::path directory_;
    std::filesystem::path currentPath_;
    std::ofstream stream_;

    static std::string_view LevelToString(LogLevel level) noexcept;

    // Открывает журнал при первой записи и при смене локальной даты.
    void OpenForDate(std::string_view date);

public:
    // По умолчанию журнал хранится в %LOCALAPPDATA%\VPlug\Log.
    FileLogger() = default;
    explicit FileLogger(std::filesystem::path directory);

    // Сообщение передаётся в UTF-8. Ошибка записи не прерывает аудит.
    void Log(LogLevel level, std::string_view message) noexcept override;
};

}
