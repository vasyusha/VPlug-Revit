#include "../../include/rules/check_parameter.hpp"
#include "../../include/rules/matches_operation.hpp"

#include <stdexcept>

namespace
{

namespace model = ::vplug::core::model;
namespace config = ::vplug::modules::parameterAudit::config;
namespace result = ::vplug::modules::parameterAudit::result;

result::IssueReason determine_issue_reason(
    const std::optional<model::Parameter>& parameter,
    const config::Operation& operation)
{

    if(!parameter)
    {
        return result::IssueReason::Missing;
    }
    else if(std::holds_alternative<config::Filled>(operation))
    {
        return result::IssueReason::Empty;
    }
    else if(std::holds_alternative<config::Empty>(operation))
    {
        return result::IssueReason::UnexpectedFilled;
    }
    else if(std::holds_alternative<config::Exists>(operation))
    {
        return result::IssueReason::Missing;
    }
    else if(std::holds_alternative<config::Absent>(operation))
    {
        return result::IssueReason::UnexpectedPresence;
    }
    else if(std::holds_alternative<config::Equals>(operation) ||
            std::holds_alternative<config::OneOf>(operation) ||
            std::holds_alternative<config::NoOneOf>(operation))
    {
        return result::IssueReason::UnexpectedValue;
    }
    else if(std::holds_alternative<config::Regex>(operation))
    {
        return result::IssueReason::RegexMismatch;
    }
    throw std::logic_error("error determine_issue_reason");
}
}

namespace vplug::modules::parameterAudit::rules
{

std::optional<result::ParameterIssue> check_parameter(
    const std::optional<model::Parameter>& parameter,
    const config::AuditParameter& rule,
    std::size_t requirementIndex)
{
    if(matches_operation(parameter, rule.condition.op))
        return std::nullopt;

    return result::ParameterIssue{
        .requirementIndex = requirementIndex,
        .reason = determine_issue_reason(parameter, rule.condition.op),
        .actualValue = parameter ? parameter->value() : std::nullopt
    };
}
}
