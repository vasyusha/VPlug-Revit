#include "ElementQuery.hpp"
#include "interop/Utf8.hpp"

#include <stdexcept>

using namespace System;
using namespace Autodesk::Revit::DB;

namespace VPlug::Revit2022::Revit
{
namespace
{
// Преобразуем только проверенные имена встроенных категорий и 32-битные ID Revit 2022.
ElementId^ GetCategoryId(const config::CategorySelector& category)
{
    if(const auto* id = std::get_if<config::prop::ElementId>(&category))
    {
        const auto rawId = id->value();
        if(rawId < Int32::MinValue || rawId > Int32::MaxValue)
            throw std::out_of_range("Category ID is outside the Int32 range");
        return gcnew ElementId(static_cast<int>(rawId));
    }

    const auto& bic = std::get<config::BuiltInCategoryName>(category);
    auto name = Interop::FromUtf8(bic.value);
    BuiltInCategory builtInCategory;
    if(!Enum::IsDefined(BuiltInCategory::typeid, name) ||
       !Enum::TryParse<BuiltInCategory>(name, builtInCategory))
        throw std::invalid_argument("Unknown BuiltInCategory: " + bic.value);
    return gcnew ElementId(builtInCategory);
}

// Один фильтр объединяет категории через ИЛИ. Имя и ID могут обозначать одну категорию.
void ApplyCategories(FilteredElementCollector^ collector, const std::vector<config::CategorySelector>& categories)
{
    if(categories.empty())
        return;

    auto ids = gcnew System::Collections::Generic::Dictionary<int, ElementId^>();
    for(const auto& category : categories)
    {
        auto id = GetCategoryId(category);
        ids[id->IntegerValue] = id;
    }

    auto filter = gcnew ElementMulticategoryFilter(ids->Values);
    try
    {
        collector->WherePasses(filter);
    }
    finally
    {
        delete filter;
    }
}
}

FilteredElementCollector^ CreateElementCollector(
    Document^ doc, config::Target target,
    const std::vector<config::CategorySelector>& categories, ElementId^ viewId)
{
    auto collector = viewId == nullptr ? gcnew FilteredElementCollector(doc)
                                       : gcnew FilteredElementCollector(doc, viewId);
    bool transferOwnership = false;
    try
    {
        ApplyCategories(collector, categories);

        // Коллектор вида возвращает экземпляры. Каждый их тип учитываем ровно один раз.
        if(viewId != nullptr && target == config::Target::Type)
        {
            collector->WhereElementIsNotElementType();
            auto ids = gcnew System::Collections::Generic::Dictionary<int, ElementId^>();
            for each(Element^ instance in collector)
            {
                auto id = instance->GetTypeId();
                if(id != nullptr && id->IntegerValue != -1)
                    ids[id->IntegerValue] = id;
            }
            if(ids->Count == 0) return nullptr;
            return gcnew FilteredElementCollector(doc, ids->Values);
        }

        if(target == config::Target::Type)
            collector->WhereElementIsElementType();
        else
            collector->WhereElementIsNotElementType();

        transferOwnership = true;
        return collector;
    }
    finally
    {
        if(!transferOwnership) delete collector;
    }
}
}
