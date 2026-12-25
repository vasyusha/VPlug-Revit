#pragma once

#include "../interfaces/i_parameter_reader.hpp"
#include <vector>
#include "../config/audit_config.hpp"


namespace vplug::modules::parameterAudit::rules
{

/// Проверяет фильтры по порядку до первого несовпадения. Пустой список пропускает элемент.
bool matches_filters(
    interfaces::IParameterReader& reader,
    const std::vector<config::ParameterCondition>& filters);

}
