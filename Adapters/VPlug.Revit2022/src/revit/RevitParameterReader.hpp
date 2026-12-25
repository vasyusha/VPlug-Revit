#pragma once

#include "interfaces/i_parameter_reader.hpp"

#include <vcclr.h>

namespace VPlug::Revit2022::Revit
{

namespace audit = ::vplug::modules::parameterAudit;
namespace model = ::vplug::core::model;

/// Связывает нативные правила с одним элементом на время синхронного вызова Revit API.
class RevitParameterReader final
    : public audit::interfaces::IParameterReader
{
public:
    explicit RevitParameterReader(
        Autodesk::Revit::DB::Element^ element);

    /// Читает параметр по запросу фильтра или правила аудита.
    std::optional<model::Parameter> read(
        const audit::config::ParameterCondition& condition) override;

private:
    /// Удерживает управляемую ссылку, пока нативный модуль запрашивает параметры.
    gcroot<Autodesk::Revit::DB::Element^> element_;
};

}