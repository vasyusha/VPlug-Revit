#pragma once

#include "model/parameter.hpp"
#include "config/audit_config.hpp"

#include <optional>

namespace VPlug::Revit2022::Revit
{
	namespace model = vplug::core::model;
	namespace config = vplug::modules::parameterAudit::config;

	std::optional<model::Parameter> ReadParameter(
		Autodesk::Revit::DB::Element^ element,
		const config::ParameterCondition& condition);


}

