#include "logging/file_logger.hpp"

#include <Windows.h>
#include <ShlObj.h>
#include <format>
#include <memory>
#include <stdexcept>
#include <utility>

#pragma comment(lib, "Shell32.lib")
#pragma comment(lib, "Ole32.lib")
#pragma comment(lib, "Uuid.lib")

namespace vplug::logging
{
namespace
{
// Windows выделяет память для пути даже при некоторых ошибках вызова.
std::filesystem::path GetDefaultDirectory()
{
    PWSTR path = nullptr;
    const auto result = SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &path);
    const std::unique_ptr<wchar_t, decltype(&CoTaskMemFree)> guard(path, &CoTaskMemFree);
    if(FAILED(result) || !path)
        throw std::runtime_error("Failed to get LocalAppData");

    return std::filesystem::path(path) / L"VPlug" / L"Log";
}
}

FileLogger::FileLogger(std::filesystem::path directory)
    : directory_(std::move(directory))
{
}

std::string_view FileLogger::LevelToString(LogLevel level) noexcept
{
    switch(level)
    {
        case LogLevel::info: return "INFO";
        case LogLevel::error: return "ERROR";
        default: return "UNKNOWN";
    }
}

void FileLogger::OpenForDate(std::string_view date)
{
    if(directory_.empty())
        directory_ = GetDefaultDirectory();

    const auto path = directory_ / std::format("{}.txt", date);
    if(stream_.is_open() && stream_ && currentPath_ == path)
        return;

    // После ошибки повторяем попытку открытия при следующей записи.
    if(stream_.is_open())
        stream_.close();

    stream_.clear();
    std::filesystem::create_directories(directory_);
    currentPath_ = path;
    stream_.open(path, std::ios::app);
}

void FileLogger::Log(LogLevel level, std::string_view message) noexcept
{
    try
    {
        const std::lock_guard lock(mutex_);

        // Имя файла и время записи берём из одного снимка времени.
        SYSTEMTIME now{};
        GetLocalTime(&now);
        const auto date = std::format("{:04}-{:02}-{:02}", now.wYear, now.wMonth, now.wDay);
        OpenForDate(date);

        if(stream_)
        {
            stream_ << std::format("[{} {:02}:{:02}:{:02}.{:03}] [{}] {}\n",
                date, now.wHour, now.wMinute, now.wSecond, now.wMilliseconds,
                LevelToString(level), message);
            stream_.flush();
            if(stream_)
                return;
        }
    }
    catch(...)
    {
        // Не вызываем логгер повторно при сбое самого журнала.
    }

    OutputDebugStringW(L"VPlug: failed to write the log file.\n");
}

}
