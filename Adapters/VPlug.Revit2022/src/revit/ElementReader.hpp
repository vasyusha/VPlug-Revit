#pragma once

#include "model/element.hpp"

namespace VPlug::Revit2022::Revit
{
/// Создаёт модель ядра после отбора. Параметры читает отдельно RevitParameterReader.
::vplug::core::model::Element ReadElement(Autodesk::Revit::DB::Element^ element);
}
