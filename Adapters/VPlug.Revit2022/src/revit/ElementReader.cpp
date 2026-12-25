#include "ElementReader.hpp"
#include "interop/Utf8.hpp"

namespace VPlug::Revit2022::Revit
{
::vplug::core::model::Element ReadElement(Autodesk::Revit::DB::Element^ element)
{
    namespace model = ::vplug::core::model;
    namespace prop = model::prop;
    const auto id = element->Id->IntegerValue;
    auto name = element->Name;
    if(System::String::IsNullOrWhiteSpace(name))
        name = System::String::Format(L"Элемент {0}", id);

    // VersionGuid отражает версию. Для поиска элемента в отчёте используется UniqueId.
    return model::Element{
        prop::Guid{Interop::ToUtf8(element->VersionGuid.ToString("D"))},
        prop::UniqueId{Interop::ToUtf8(element->UniqueId)},
        prop::ElementId{id},
        prop::Name{Interop::ToUtf8(name)}
    };
}
}
