#pragma once

#include "../../result/audit_result.hpp"

#include <filesystem>

namespace vplug::modules::parameterAudit::report
{

/// Сохраняет автономный HTML в UTF-8 по снимку аудита без доступа к документу Revit.
/// При ошибке записи или замены файла исключение передаётся адаптеру для уведомления пользователя.
void export_html_report(
    const result::AuditResult& result,
    const std::filesystem::path& path);

}
