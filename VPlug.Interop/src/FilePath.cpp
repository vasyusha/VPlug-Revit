#include "../include/interop/FilePath.hpp"

#include <msclr/marshal_cppstd.h>

namespace VPlug::Interop
{
std::filesystem::path ToFilePath(System::String^ path)
{
    if(path == nullptr)
        throw gcnew System::ArgumentNullException("path");

    return std::filesystem::path{msclr::interop::marshal_as<std::wstring>(path)};
}
}
