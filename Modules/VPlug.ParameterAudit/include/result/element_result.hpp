#pragma once

#include "model/property/elementid.hpp"
#include "model/property/uniqueid.hpp"
#include "model/property/name.hpp"
#include "statistics.hpp"

#include "parameter_issue.hpp"

#include <optional>
#include <stdexcept>
#include <vector>
#include <utility>

namespace vplug::modules::parameterAudit::result
{

namespace prop = ::vplug::core::model::property;

/// Результаты проверки одного элемента в рамках одной группы.
struct ElementResult
{
    /// ID элемента в проверяемом документе Revit.
    prop::ElementId id;
    /// Уникальный идентификатор Revit для повторного поиска элемента в документе.
    prop::UniqueId uniqueId;
    /// Имя элемента для отображения в отчёте.
    prop::Name name;

    /// Результаты всех выполненных правил группы для элемента. Фильтры сюда не входят.
    Statistics parameterStats;
    /// Подробности нарушений. Успешные проверки учитываются только в parameterStats.
    std::vector<ParameterIssue> issues;

    /// Вызывается один раз для каждого проверенного правила. std::nullopt означает успех, ParameterIssue — нарушение.
    void add_check(std::optional<ParameterIssue> issue)
    {
        if(issue)
        {
            // До record() число проверок равно индексу текущего правила.
            if(issue->requirementIndex != parameterStats.total())
                throw std::logic_error("Unexpected audit requirement index");
            issues.push_back(std::move(*issue));
        }

        parameterStats.record(!issue.has_value());
    }
};
}
