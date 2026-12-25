#pragma once

#include "config/audit_config.hpp"

#include <vector>

namespace VPlug::Revit2022::Revit
{
namespace config = vplug::modules::parameterAudit::config;

/// viewId ограничивает отбор видимостью на выбранном виде. nullptr означает весь документ.
/// Для типов на виде возвращает уникальные типы видимых экземпляров или nullptr, если их нет.
/// Вызывающий код освобождает полученный коллектор в finally.
Autodesk::Revit::DB::FilteredElementCollector^ CreateElementCollector(
	Autodesk::Revit::DB::Document^ doc, 
	config::Target target,
	const std::vector<config::CategorySelector>& categories,
    Autodesk::Revit::DB::ElementId^ viewId = nullptr);

}

