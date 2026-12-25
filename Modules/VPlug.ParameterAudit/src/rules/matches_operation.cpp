#include "../../include/rules/matches_operation.hpp"

#include <algorithm>
#include <regex>

namespace vplug::modules::parameterAudit::rules
{

bool filled(const std::optional<vplug::core::model::Parameter>& parameter)
{
    if(!parameter || !parameter->value())
        return false;

    if(const auto* value = std::get_if<std::string>(&*parameter.value().value()))
        return value->find_first_not_of(" \t\r\n") != std::string::npos;

    return true;
}

bool empty(const std::optional<vplug::core::model::Parameter>& parameter)
{
    return parameter.has_value() && !filled(parameter);
}

bool equals(const std::optional<vplug::core::model::Parameter>& parameter, const config::Equals& operation)
{
    if(!parameter || !parameter->value())
        return false;

    return *parameter->value() == operation.value;
}


bool matches_operation(
    const std::optional<vplug::core::model::Parameter>& parameter,
    const config::Operation& operation)
{

    if(std::holds_alternative<config::Filled>(operation))
    {
        return filled(parameter);
    }
    else if(std::holds_alternative<config::Empty>(operation))
    {
        return empty(parameter);
    }
    else if(std::holds_alternative<config::Exists>(operation))
    {
        return parameter.has_value();
    }
    else if(std::holds_alternative<config::Absent>(operation))
    {
        return !parameter.has_value();
    }
    else if(const auto* op = std::get_if<config::Equals>(&operation))
    {
        return equals(parameter, *op);
    }
    else if(std::holds_alternative<config::OneOf>(operation) || std::holds_alternative<config::NoOneOf>(operation))
    {
        // Отсутствие значения не считается успешным исключением из списка.
        if(!parameter || !parameter->value())
            return false;

        const auto* excluded = std::get_if<config::NoOneOf>(&operation);
        const auto& values = excluded ? excluded->values : std::get<config::OneOf>(operation).values;
        const bool found = std::find(values.begin(), values.end(), *parameter->value()) != values.end();
        return excluded ? !found : found;
    }
    else if(const auto* op = std::get_if<config::Regex>(&operation))
    {
        if(!parameter || !parameter->value())
            return false;
    
        if(const auto* op_string = std::get_if<std::string>(&*parameter->value()))
        {
            const std::regex pattern{ op->pattern };
            return std::regex_match(*op_string, pattern);
        }
        else
        {
            return false;
        }

    }

    return false;
}

}
