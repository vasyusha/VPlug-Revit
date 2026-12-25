#pragma once

#include "config/audit_config.hpp"

#include <format>
#include <iostream>
#include <string>
#include <variant>

namespace vplug::tests::parameterAudit
{
namespace config = modules::parameterAudit::config;

inline std::string value_to_string(const config::prop::ParameterValue& value)
{
    if(const auto* number = std::get_if<std::int32_t>(&value))
        return std::to_string(*number);
    if(const auto* number = std::get_if<double>(&value))
        return std::format("{}", *number);
    if(const auto* text = std::get_if<std::string>(&value))
        return *text;
    return std::to_string(std::get<config::prop::ElementId>(value).value());
}

inline void print_condition(const config::ParameterCondition& condition)
{
    std::cout << "  " << condition.name.value()
              << " [" << (condition.owner == config::Owner::Self ? "self" : "type") << "]";
    if(condition.guid)
        std::cout << " GUID=" << condition.guid->to_string();

    const auto& op = condition.op;
    if(std::holds_alternative<config::Filled>(op))
        std::cout << " filled";
    else if(std::holds_alternative<config::Empty>(op))
        std::cout << " empty";
    else if(std::holds_alternative<config::Exists>(op))
        std::cout << " exists";
    else if(std::holds_alternative<config::Absent>(op))
        std::cout << " absent";
    else if(const auto* equals = std::get_if<config::Equals>(&op))
        std::cout << " equals " << value_to_string(equals->value);
    else if(std::holds_alternative<config::OneOf>(op) || std::holds_alternative<config::NoOneOf>(op))
    {
        const auto* excluded = std::get_if<config::NoOneOf>(&op);
        const auto& values = excluded ? excluded->values : std::get<config::OneOf>(op).values;
        std::cout << (excluded ? " NoOneOf [" : " oneOf [");
        for(std::size_t i = 0; i < values.size(); ++i)
        {
            if(i > 0)
                std::cout << ", ";
            std::cout << value_to_string(values[i]);
        }
        std::cout << "]";
    }
    else
        std::cout << " regex " << std::get<config::Regex>(op).pattern;
    std::cout << '\n';
}

inline void outConsoleConfig(const config::AuditConfig& cfg)
{
    std::cout << cfg.name.value() << '\n';
    if(cfg.message)
        std::cout << cfg.message->value() << '\n';

    for(const auto& group : cfg.groups)
    {
        std::cout << "\nГруппа " << group.id << ": " << group.name.value() << '\n'
                  << "target: " << (group.target == config::Target::Instance ? "instance" : "type") << '\n';
        for(const auto& category : group.categories)
        {
            if(const auto* id = std::get_if<config::prop::ElementId>(&category))
                std::cout << "Category id: " << id->value() << '\n';
            else
                std::cout << "Category builtInCategory: "
                          << std::get<config::BuiltInCategoryName>(category).value << '\n';
        }

        std::cout << "Фильтры (" << group.filters.size() << ")\n";
        for(const auto& filter : group.filters)
            print_condition(filter);

        std::cout << "Параметры (" << group.parameters.size() << ")\n";
        for(const auto& parameter : group.parameters)
        {
            print_condition(parameter.condition);
            if(parameter.message)
                std::cout << "    " << parameter.message->value() << '\n';
        }
        if(group.messages.group)
            std::cout << "Сообщение группы: " << group.messages.group->value() << '\n';
        if(group.messages.element)
            std::cout << "Сообщение элемента: " << group.messages.element->value() << '\n';
    }
}
}
