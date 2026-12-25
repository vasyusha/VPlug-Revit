#pragma once

#include <string>

namespace VPlug
{
namespace Interop
{

/// Преобразование между UTF-8 нативных модулей и UTF-16 интерфейсов Revit и WPF.
/// Обе функции сохраняют пустую строку. ToUtf8 требует непустую ссылку на объект строки.
System::String^ FromUtf8(const std::string& text);
std::string ToUtf8(System::String^ text);

}
}
