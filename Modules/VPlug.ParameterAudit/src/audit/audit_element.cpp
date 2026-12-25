#include "../../include/audit/audit_element.hpp"
#include "../../include/rules/check_parameter.hpp"
#include <cstddef>

namespace vplug::modules::parameterAudit::audit
{
result::ElementResult audit_element(
    const ::vplug::core::model::Element& element,
    interfaces::IParameterReader& reader,
    const config::AuditGroup& group)
{
    result::ElementResult result
    {
        .id = element.element_id(),
        .uniqueId = element.unique_id(),
        .name = element.name()
    };

    // Одно имя параметра может встречаться в нескольких независимых правилах.
    for(std::size_t i = 0; i < group.parameters.size(); ++i)
    {
        const auto& rule = group.parameters[i];
        const auto parameter = reader.read(rule.condition);
        result.add_check(rules::check_parameter(parameter, rule, i));
    }

    return result;
}
}
