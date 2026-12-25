#pragma once

#include "model/parameter.hpp"
#include "../config/audit_config.hpp"

#include <optional>

namespace vplug::modules::parameterAudit::rules
{

/// Общее сравнение для отбора и аудита. Отсутствие параметра удовлетворяет только absent.
bool matches_operation(
    const std::optional<vplug::core::model::Parameter>& parameter,
    const config::Operation& operation);

}