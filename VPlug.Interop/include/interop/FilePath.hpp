#pragma once

#include <filesystem>

namespace VPlug::Interop
{
/// Сохраняет исходный путь Windows в UTF-16, включая кириллицу в имени отчёта.
std::filesystem::path ToFilePath(System::String^ path);
}
