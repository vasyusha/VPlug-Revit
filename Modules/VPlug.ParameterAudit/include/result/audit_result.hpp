#pragma once

#include "model/property/name.hpp"
#include "statistics.hpp"
#include "model/property/message.hpp"
#include "group_result.hpp"

#include <chrono>
#include <string>
#include <vector>
#include <utility>
#include <optional>

namespace vplug::modules::parameterAudit::result
{

namespace prop = ::vplug::core::model::property;

/// Итог одного запуска аудита документа. Результаты собираются от отдельных правил к элементам и группам.
struct AuditResult
{
    /// Название аудита из конфигурации.
    prop::Name name;
    /// Необязательное общее сообщение для отчёта.
    std::optional<prop::Message> message;
    /// Название проверенного документа Revit.
    std::string documentName;
    /// Путь из Revit. Для несохранённого документа может быть пустым.
    std::string documentPath;
    /// Имя пользователя Revit на момент запуска.
    std::string checkedBy;
    /// Время начала проверки. Форматирование даты выполняет экспортёр.
    std::chrono::system_clock::time_point checkedAt;
    /// Длительность по монотонным часам, без времени вывода в WPF.
    double durationSeconds = 0.0;
    /// Снимок области при запуске: вся модель или имя и ID выбранного 3D-вида.
    std::string scopeName = "Вся модель";
    /// Заполняется только при проверке связи. documentName и documentPath всегда относятся к проверенному файлу.
    std::optional<std::string> hostDocumentName;

    /// Статистика групп с проверенными элементами. Группа успешна, если все её элементы прошли проверку.
    Statistics groupStats;
    /// Число проверок элементов по группам. Один элемент в двух группах учитывается дважды.
    Statistics elementStats;
    /// Статистика всех выполненных правил. Каждое применение правила к элементу учитывается отдельно.
    Statistics parameterStats;
    /// Все добавленные группы в порядке обработки, включая группы без проверенных элементов.
    std::vector<GroupResult> groups;

    /// Вызывается один раз после завершения add_element для всей группы. Сохраняет группу и обновляет итоги.
    void add_group(GroupResult group)
    {
        groups.push_back(std::move(group));
        const auto& added = groups.back();
        if(added.elementStats.total() != 0)
            groupStats.record(added.elementStats.is_passed());

        elementStats.merge(added.elementStats);
        parameterStats.merge(added.parameterStats);
    }
};
}
