#pragma once

#include "../config/audit_config.hpp"
#include "model/property/name.hpp"
#include "statistics.hpp"
#include "element_result.hpp"

#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>
#include <utility>

namespace vplug::modules::parameterAudit::result
{

namespace prop = ::vplug::core::model::property;

/// Результаты одной группы конфигурации после отбора и проверки элементов.
struct GroupResult
{
    /// Уникальный в пределах конфигурации идентификатор группы.
    std::string id;
    /// Название группы для таблицы WPF и HTML-отчёта.
    prop::Name name;
    /// Необязательные сообщения из конфигурации для группы и её элементов.
    config::GroupMessages messages;
    /// Копия условий отбора для отчёта. Пустой список означает отсутствие фильтров по параметрам.
    std::vector<config::ParameterCondition> filters;

    /// Экземпляры или типы.
    config::Target target;

    /// Категории поиска. Пустой список означает все категории.
    std::vector<config::CategorySelector> categories;

    /// Снимок правил в порядке проверки. После добавления элементов порядок менять нельзя.
    std::vector<config::AuditParameter> requirements;

    /// Число кандидатов после отбора по target и категории, до применения filters. Задаётся отдельно.
    std::size_t candidateCount = 0;
    /// Статистика проверенных элементов. Несколько нарушений одного элемента считаются одним неуспешным результатом.
    Statistics elementStats;
    /// Суммарная статистика проверок параметров по всем элементам группы.
    Statistics parameterStats;

    /// Все проверенные элементы для вкладок «Все», «Успешные» и «Ошибки».
    std::vector<ElementResult> elements;

    /// Копируем описание один раз на группу. Отчёт не зависит от времени жизни конфигурации.
    explicit GroupResult(const config::AuditGroup& group)
        : id(group.id), name(group.name), messages(group.messages), filters(group.filters),
          target(group.target), categories(group.categories), requirements(group.parameters)
    {
    }

    /// Вызывается после всех add_check для элемента. Пропускает элементы без выполненных проверок.
    /// Учитывает элемент один раз и добавляет результаты каждого его правила в parameterStats.
    void add_element(ElementResult element)
    {
        const auto stats = element.parameterStats;
        if(stats.total() == 0)
            return;

        // Непроверенные правила нельзя показывать в отчёте как успешные.
        if(stats.total() != requirements.size())
            throw std::logic_error("Incomplete audit for group " + id);

        elements.push_back(std::move(element));

        elementStats.record(stats.is_passed());
        parameterStats.merge(stats);
    }
};
}
