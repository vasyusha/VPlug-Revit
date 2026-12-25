#pragma once

#include "model/parameter.hpp"
#include "../config/audit_config.hpp"
#include "../result/parameter_issue.hpp"

#include <cstddef>
#include <optional>

namespace vplug::modules::parameterAudit::rules
{

namespace model = ::vplug::core::model;
namespace config = ::vplug::modules::parameterAudit::config;

/// Возвращает нарушение с индексом правила в группе либо nullopt при успехе.
std::optional<result::ParameterIssue> check_parameter(
    const std::optional<model::Parameter>& parameter,
    const config::AuditParameter& rule,
    std::size_t requirementIndex);
}
