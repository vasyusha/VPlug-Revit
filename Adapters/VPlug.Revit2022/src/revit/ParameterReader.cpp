#include "ParameterReader.hpp"

#include "interop/Utf8.hpp"

using namespace System;

using namespace Autodesk::Revit::DB;

namespace VPlug::Revit2022::Revit
{
namespace
{
// Читаем исходное значение для сравнения. Double остаётся во внутренних единицах Revit.
std::optional<model::prop::ParameterValue> ReadValue(Parameter^ parameter)
{
    if(!parameter->HasValue)
        return std::nullopt;

    switch(parameter->StorageType)
    {
    case StorageType::String:
    {
        auto text = parameter->AsString();
        if(text == nullptr)
            return std::nullopt;
        return Interop::ToUtf8(text);
    }
    case StorageType::Integer:
        return parameter->AsInteger();
    case StorageType::Double:
        return parameter->AsDouble();
    case StorageType::ElementId:
    {
        auto id = parameter->AsElementId();
        if(id == nullptr || id == ElementId::InvalidElementId)
            return std::nullopt;
        return model::prop::ElementId{id->IntegerValue};
    }
    case StorageType::None:
        return std::nullopt;
    default:
        throw std::invalid_argument("Unsupported Revit parameter storage type");
    }
}
}

std::optional<model::Parameter> ReadParameter(
    Element^ element,
    const config::ParameterCondition& condition)
{
    if(element == nullptr)
        throw std::invalid_argument("ReadParameter requires an element");

    auto ownerElement = element;

    if(condition.owner == config::Owner::Type &&
       dynamic_cast<ElementType^>(element) == nullptr)
    {
        auto typeId = element->GetTypeId();
        if(typeId == ElementId::InvalidElementId)
            return std::nullopt;

        ownerElement = element->Document->GetElement(typeId);
        if(ownerElement == nullptr)
            return std::nullopt;
    }

    Autodesk::Revit::DB::Parameter^ parameter = nullptr;

    // Для общих параметров GUID имеет приоритет. По имени допускается только одно совпадение.
    if(condition.guid)
    {
        auto guid = System::Guid::Parse(Interop::FromUtf8(condition.guid->to_string()));
        parameter = ownerElement->Parameter[guid];
    }
    else
    {
        auto name = Interop::FromUtf8(condition.name.value());
        auto matches = ownerElement->GetParameters(name);

        if(matches->Count > 1)
            throw std::invalid_argument("Ambiguous parameter name: " + condition.name.value());

        if(matches->Count == 1)
            parameter = matches[0];
    }

    if(parameter == nullptr)
        return std::nullopt;

    std::optional<model::prop::Guid> guid;
    if(parameter->IsShared)
        guid.emplace(Interop::ToUtf8(parameter->GUID.ToString("D")));

    return model::Parameter{
        model::prop::ElementId{parameter->Id->IntegerValue},
        model::prop::Name{Interop::ToUtf8(parameter->Definition->Name)},
        std::move(guid),
        ReadValue(parameter)
    };
}

}
