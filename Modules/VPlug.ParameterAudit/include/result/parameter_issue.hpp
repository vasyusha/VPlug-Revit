#pragma once

#include "model/property/parametervalue.hpp"

#include <cstddef>
#include <optional>

namespace vplug::modules::parameterAudit::result
{

namespace prop = ::vplug::core::model::property;

/// Причина, по которой параметр не прошёл правило проверки.
enum class IssueReason
{
    /// Параметр отсутствует у выбранного владельца.
    Missing,
    /// Параметр найден, но значение отсутствует, строка пуста или содержит только пробельные символы.
    Empty,
    /// Правило absent требует отсутствия параметра, но он найден.
    UnexpectedPresence,
    /// Правило empty требует пустого значения, но параметр заполнен.
    UnexpectedFilled,
    /// Значение не удовлетворяет условию equals, oneOf или NoOneOf.
    UnexpectedValue,
    /// Строка не соответствует регулярному выражению целиком.
    RegexMismatch
};

/// Одно нарушение одного правила. У одного параметра может быть несколько нарушений.
struct ParameterIssue
{
    /// Индекс с нуля в GroupResult::requirements. Имя, GUID, операция и сообщение хранятся в группе.
    std::size_t requirementIndex;
    /// Причина нарушения отличает отсутствующий параметр от пустого.
    IssueReason reason;
    /// Значение из модели, если оно было доступно.
    std::optional<prop::ParameterValue> actualValue;
};

}
