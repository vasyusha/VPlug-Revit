#include "../../include/rules/matches_filters.hpp"
#include "../../include/rules/matches_operation.hpp"

namespace vplug::modules::parameterAudit::rules
{
bool matches_filters(
    interfaces::IParameterReader& reader,
    const std::vector<config::ParameterCondition>& filters)
{
    for(const auto& filter : filters)
    {
        const auto parameter = reader.read(filter);

        if(!matches_operation(parameter, filter.op))
            return false;
    }

    return true;
}
}
