#pragma once

#include "model/property/elementid.hpp"
#include "model/property/guid.hpp"
#include "model/property/message.hpp"
#include "model/property/name.hpp"
#include "model/property/parametervalue.hpp"

#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace vplug::modules::parameterAudit::config
{
namespace prop = core::model::property;

/// Область поиска: "instance" — экземпляры, "type" — типы элементов.
enum class Target { Instance, Type };
/// Владелец параметра: "self" — выбранный элемент, "type" — тип выбранного экземпляра.
enum class Owner { Self, Type };

/// Символьное имя встроенной категории Revit.
struct BuiltInCategoryName
{
    /// builtInCategory — обязательно при выборе категории по имени, например "OST_Walls".
    std::string value;
};

/// Одна категория задаётся числовым id или именем builtInCategory.
using CategorySelector = std::variant<prop::ElementId, BuiltInCategoryName>;

/// "filled": параметр существует и заполнен. Пустая или пробельная строка не проходит, числовой ноль проходит.
struct Filled {};
/// "empty": параметр существует, но значение не задано или строка пуста либо состоит из пробельных символов.
struct Empty {};
/// "exists": параметр присутствует у владельца, значение может быть любым.
struct Exists {};
/// "absent": у проверенного владельца параметр отсутствует.
struct Absent {};

/// "equals": значение параметра должно совпадать с заданным значением.
struct Equals
{
    /// value — обязательно для equals. Значение для сравнения с учётом типа параметра.
    prop::ParameterValue value;
};

/// "oneOf": значение параметра должно совпадать хотя бы с одним из перечисленных.
struct OneOf
{
    /// values — обязательный для oneOf непустой список допустимых значений.
    std::vector<prop::ParameterValue> values;
};

/// "NoOneOf": значение должно быть задано и не входить в непустой список запрещённых значений.
struct NoOneOf
{
    std::vector<prop::ParameterValue> values;
};

/// "regex": вся строка должна соответствовать регулярному выражению.
struct Regex
{
    /// pattern — обязательная для regex строка с регулярным выражением.
    std::string pattern;
};

/// Одна операция на условие. filled, empty, exists и absent не требуют дополнительных полей.
using Operation = std::variant<Filled, Empty, Exists, Absent, Equals, OneOf, NoOneOf, Regex>;

/// Общее описание параметра и условия для фильтра или проверки.
struct ParameterCondition
{
    /// name — обязательно. Имя параметра для поиска или отображения при заданном GUID.
    prop::Name name;
    /// op — обязательно. Определяет проверку и необходимые дополнительные поля.
    Operation op;
    /// owner — необязательно. По умолчанию "self".
    Owner owner = Owner::Self;
    /// guid — необязательно. При наличии искать общий параметр по GUID, при отсутствии — по имени.
    std::optional<prop::Guid> guid = std::nullopt;
};

/// Проверка из массива parameters, выполняемая для каждого отобранного элемента.
struct AuditParameter
{
    /// Условие обязательно. В JSON его поля записываются прямо в объекте проверки, без ключа condition.
    ParameterCondition condition;
    /// message — необязательно. Текст для отчёта при нарушении этого правила.
    std::optional<prop::Message> message = std::nullopt;
};

/// Необязательные тексты для отчёта о нарушениях.
struct GroupMessages
{
    /// group — необязательно. Сообщение для группы, в которой обнаружены нарушения.
    std::optional<prop::Message> group;
    /// element — необязательно. Сообщение для каждого элемента с нарушениями в группе.
    std::optional<prop::Message> element;
};

/// Группа объединяет отбор элементов и проверки, применяемые к результату отбора.
struct AuditGroup
{
    /// id — обязательно. Уникальный строковый ключ группы в этом файле.
    std::string id;
    /// name — обязательно. Название группы для отчёта.
    prop::Name name;
    /// target — обязательно. Значение "instance" или "type".
    Target target;
    /// category — объект или массив объектов. Поля id и builtInCategory допускают одно значение или массив.
    /// Категории объединяются через ИЛИ. Пустой список означает, что category не задана.
    std::vector<CategorySelector> categories;
    /// filters — необязательно при заданной category, иначе нужен хотя бы один фильтр. Все условия соединяются через И.
    std::vector<ParameterCondition> filters;
    /// parameters — обязательный непустой список проверок.
    std::vector<AuditParameter> parameters;
    /// messages — необязательно. При отсутствии пользовательские сообщения группы и элемента не заданы.
    GroupMessages messages;
};

/// Корневой объект конфигурации аудита параметров.
struct AuditConfig
{
    /// name — обязательно. Название аудита.
    prop::Name name;
    /// groups — обязательный непустой список групп аудита.
    std::vector<AuditGroup> groups;
    /// message — необязательно. Общий текст аудита для отчёта.
    std::optional<prop::Message> message = std::nullopt;
};
}
