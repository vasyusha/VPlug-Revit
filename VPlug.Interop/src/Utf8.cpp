#include "../include/interop/Utf8.hpp"

#include <vcclr.h>
#include <cstring>

namespace VPlug
{
namespace Interop
{

System::String^ FromUtf8(const std::string& text)
{
    if(text.empty())
        return System::String::Empty;

    if(text.size() > static_cast<std::size_t>(System::Int32::MaxValue))
        throw gcnew System::ArgumentOutOfRangeException("text");

    auto bytes = gcnew array<System::Byte>(static_cast<int>(text.size()));
    pin_ptr<System::Byte> destination = &bytes[0];
    std::memcpy(destination, text.data(), text.size());

    return System::Text::Encoding::UTF8->GetString(bytes);
}

std::string ToUtf8(System::String^ text)
{
    if(text == nullptr)
        throw gcnew System::ArgumentNullException("text");
    if(text->Length == 0)
        return {};

    auto bytes = System::Text::Encoding::UTF8->GetBytes(text);
    pin_ptr<System::Byte> source = &bytes[0];
    std::string result(bytes->Length, '\0');
    std::memcpy(result.data(), source, result.size());
    return result;
}

}
}
