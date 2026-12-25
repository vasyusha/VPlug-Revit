#include <nlohmann/json.hpp>
#include "../../../include/config/json/load_audit_config_json.hpp"

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <iostream>
#include <vector>
#include <regex>
#include <utility>
#include <unordered_set>

namespace
{
nlohmann::json read_json(const std::filesystem::path& path)
{
    std::ifstream file(path, std::ios::binary);
    if(!file)
        throw std::runtime_error("Не удалось открыть файл конфигурации.");

    std::cout << "Opened configuration file: " << path << '\n';

    try
    {
        // Без этой проверки JSON оставит только последнее значение повторяющегося ключа.
        using Event = nlohmann::json::parse_event_t;
        std::vector<std::unordered_set<std::string>> keys;
        return nlohmann::json::parse(file, [&](int, Event event, nlohmann::json& item)
        {
            if(event == Event::object_start)
                keys.emplace_back();
            else if(event == Event::object_end)
                keys.pop_back();
            else if(event == Event::key)
            {
                const auto& key = item.get_ref<const std::string&>();
                if((key == "category" || key == "id" || key == "builtInCategory") &&
                   !keys.back().insert(key).second)
                    throw std::invalid_argument("Повторяется ключ " + key +
                        ". Для нескольких категорий используйте массив в category.");
            }
            return true;
        });
    }
    catch(const nlohmann::json::parse_error& error)
    {
        throw std::runtime_error(
            "Ошибка синтаксиса JSON, позиция в байтах "
            + std::to_string(error.byte) + ". " + error.what());
    }

}
}

namespace vplug::modules::parameterAudit::config::json
{

namespace
{
template<class T>
T read_integer(const nlohmann::json& value)
{
    if(value.is_number_unsigned())
    {
        const auto n = value.get<std::uint64_t>();
        if(std::in_range<T>(n))
            return static_cast<T>(n);
    }
    else if(value.is_number_integer())
    {
        const auto n = value.get<std::int64_t>();
        if(std::in_range<T>(n))
            return static_cast<T>(n);
    }
    throw std::invalid_argument("Ожидалось целое число в допустимом диапазоне.");
}

// Одно значение и массив значений разбираются по одинаковым правилам.
template<class T>
void for_each_category_value(const nlohmann::json& value, T append)
{
    if(!value.is_array())
    {
        append(value);
        return;
    }

    if(value.empty())
        throw std::invalid_argument("category: список категорий не может быть пустым.");

    for(const auto& item : value)
        append(item);
}

std::vector<CategorySelector> parse_categories(const nlohmann::json& category)
{
    std::vector<CategorySelector> result;
    for_each_category_value(category, [&](const nlohmann::json& item)
    {
        if(!item.is_object() || item.empty())
            throw std::invalid_argument("category: ожидается объект с id или builtInCategory.");

        for(const auto& [key, value] : item.items())
        {
            if(key == "id")
            {
                for_each_category_value(value, [&](const nlohmann::json& id)
                {
                    result.emplace_back(prop::ElementId{read_integer<std::int64_t>(id)});
                });
            }
            else if(key == "builtInCategory")
            {
                for_each_category_value(value, [&](const nlohmann::json& name)
                {
                    if(!name.is_string() || name.get_ref<const std::string&>().find_first_not_of(" \t\r\n") == std::string::npos)
                        throw std::invalid_argument("category.builtInCategory: ожидается непустая строка.");
                    result.emplace_back(BuiltInCategoryName{name.get<std::string>()});
                });
            }
            else
                throw std::invalid_argument("category: неизвестное поле " + key);
        }
    });
    return result;
}

prop::ParameterValue parse_value(const nlohmann::json& value)
{
    if(value.is_string())
        return value.get<std::string>();
    if(value.is_number_integer())
        return read_integer<std::int32_t>(value);
    if(value.is_number_float())
        return value.get<double>();

    throw std::invalid_argument("value: ожидается строка или число.");
}

Operation parse_operation(const nlohmann::json& rule)
{
    const auto op = rule.at("op").get<std::string>();
    if(op == "filled") return Filled{};
    if(op == "empty") return Empty{};
    if(op == "exists") return Exists{};
    if(op == "absent") return Absent{};
    if(op == "equals")
        return Equals{parse_value(rule.at("value"))};

    if(op == "oneOf" || op == "NoOneOf" || op == "noOneOf")
    {
        const auto& values = rule.at("values");
        if(!values.is_array() || values.empty())
            throw std::invalid_argument(op + ": ожидается непустой массив values.");

        std::vector<prop::ParameterValue> items;
        for(const auto& value : values)
            items.push_back(parse_value(value));
        if(op == "oneOf")
            return OneOf{std::move(items)};
        return NoOneOf{std::move(items)};
    }

    if(op == "regex")
    {
        auto pattern = rule.at("pattern").get<std::string>();
        try
        {
            std::regex validated{pattern};
        }
        catch(const std::regex_error& error)
        {
            throw std::invalid_argument(std::string("regex: неверный pattern: ") + error.what());
        }
        return Regex{std::move(pattern)};
    }

    throw std::invalid_argument("Неизвестная операция: " + op);
}

ParameterCondition parse_condition(const nlohmann::json& rule)
{
    ParameterCondition result{
        .name = prop::Name{rule.at("name").get<std::string>()},
        .op = parse_operation(rule)
    };

    const auto owner = rule.value("owner", std::string{"self"});
    if(owner == "type")
        result.owner = Owner::Type;
    else if(owner != "self")
        throw std::invalid_argument("owner: ожидается self или type.");

    if(rule.contains("guid"))
        result.guid.emplace(rule.at("guid").get<std::string>());
    return result;
}
}

std::vector<ParameterCondition> parse_filters(const nlohmann::json& filters)
{
    std::vector<ParameterCondition> result;

    for(const auto& filter : filters)
    {
        if(!filter.is_object())
            throw std::invalid_argument("Каждый фильтр должен быть объектом.");

        result.push_back(parse_condition(filter));
    }

    return result;
}

    AuditGroup parse_group(const nlohmann::json& group)
    {
        if(!group.at("id").is_string())
            throw std::invalid_argument("group id is not string");
        
        if(!group.at("name").is_string())
            throw std::invalid_argument("group name is not string");

        if(!group.at("target").is_string())
            throw std::invalid_argument("group target is not string");

        const auto category = group.find("category");
        const auto filters = group.find("filters");

        const bool hasCategory = category != group.end();
        const bool hasFilters = filters != group.end();

        if(hasFilters && !filters->is_array())
            throw std::invalid_argument("filters должно быть массивом.");

        if(!hasCategory && (!hasFilters || filters->empty()))
            throw std::invalid_argument("Укажите category или хотя бы один фильтр.");

        std::vector<ParameterCondition> parsedFilters;

        if(hasFilters)
            parsedFilters = parse_filters(*filters);


        const auto target = group.at("target").get<std::string>();
        if(target != "instance" && target != "type")
            throw std::invalid_argument("target: ожидается instance или type.");

        AuditGroup result{
            .id = group.at("id").get<std::string>(),
            .name = prop::Name{group.at("name").get<std::string>()},
            .target = target == "instance" ? Target::Instance : Target::Type,
            .categories = hasCategory ? parse_categories(*category) : std::vector<CategorySelector>{},
            .filters = std::move(parsedFilters),
            .parameters = {},
            .messages = {}
        };

        const auto& parameters = group.at("parameters");
        if(!parameters.is_array() || parameters.empty())
            throw std::invalid_argument("parameters: ожидается непустой массив.");
        for(const auto& parameter : parameters)
        {
            AuditParameter check{parse_condition(parameter)};
            if(parameter.contains("message"))
                check.message.emplace(parameter.at("message").get<std::string>());
            result.parameters.push_back(std::move(check));
        }

        if(group.contains("messages"))
        {
            const auto& messages = group.at("messages");
            if(!messages.is_object())
                throw std::invalid_argument("messages: ожидается объект.");
            if(messages.contains("group"))
                result.messages.group.emplace(messages.at("group").get<std::string>());
            if(messages.contains("element"))
                result.messages.element.emplace(messages.at("element").get<std::string>());
        }
        return result;
    }


    AuditConfig load_audit_config(const std::filesystem::path& path)
    {
        const auto doc = read_json(path);
        
        AuditConfig cfg
        {
            .name = prop::Name{doc.at("name").get<std::string>()},
            .groups = {}
        };

        if(doc.contains("message"))
            cfg.message.emplace(doc.at("message").get<std::string>());

        const auto& groups = doc.at("groups");

        if(!groups.is_array())
            throw std::invalid_argument("Поле groups должно быть массивом.");

        if(groups.empty())
            throw std::invalid_argument("Массив groups должен содержать хотя бы одну группу.");

        std::unordered_set<std::string> seenIds;

        for(const auto& groupJson : groups)
        {
            auto group = parse_group(groupJson);
            
            if(!seenIds.insert(group.id).second)
                throw std::invalid_argument("Duplicate group id: " + group.id);

            cfg.groups.push_back(std::move(group));
        }
         return cfg;
    }
}


