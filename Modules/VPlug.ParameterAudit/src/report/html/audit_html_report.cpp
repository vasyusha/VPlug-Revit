#include "../../../include/report/html/audit_html_report.hpp"

#include "reporting/html/html_components.hpp"
#include "reporting/html/html_document.hpp"
#include "reporting/html/html_escape.hpp"

#include <ctime>
#include <format>
#include <fstream>
#include <random>
#include <stdexcept>
#include <type_traits>

namespace vplug::modules::parameterAudit::report
{
namespace html = ::vplug::reporting::html;

namespace
{
using html::HtmlWriter;
using result::Statistics;

// Все значения из Revit и JSON передаются через element или escape_html.
// Номера таблиц генерируются отдельно от пользовательских идентификаторов групп.
void write_meta_item(HtmlWriter& w, std::string_view label, std::string_view value)
{
    w.line(R"(<div class="meta-item">)" + html::escape_html(label) + ": <strong>"
        + html::escape_html(value.empty() ? "—" : value) + "</strong></div>");
}

std::string local_time(std::chrono::system_clock::time_point time)
{
    const auto seconds = std::chrono::system_clock::to_time_t(time);
    std::tm local{};
    char date[32]{};
    if(localtime_s(&local, &seconds) != 0 ||
       !std::strftime(date, sizeof(date), "%d.%m.%Y %H:%M:%S", &local))
        return "—";
    return date;
}

void write_report_header(HtmlWriter& w, const result::AuditResult& report)
{
    w.open_tag("section", {{"class", "report-header"}});
    w.open_tag("div");
    w.element("div", "Отчёт: заполнение параметров", {{"class", "report-title"}});
    w.line(R"(<div class="report-tag"><span class="dot"></span>Аналитический отчёт</div>)");
    w.close_tag("div");

    w.open_tag("div", {{"class", "meta"}});
    write_meta_item(w, "Модель", report.documentName);
    write_meta_item(w, "Путь", report.documentPath);
    write_meta_item(w, "Проверил", report.checkedBy);
    write_meta_item(w, "Дата отчёта", local_time(report.checkedAt));
    write_meta_item(w, "Таймер проверки", std::format("{:.3f} с", report.durationSeconds));
    write_meta_item(w, "Модуль", "Проверка заполнения параметров");
    // В поле «Модель» уже указана проверенная связь. Отдельно показываем, откуда запущен аудит.
    if(report.hostDocumentName)
    {
        write_meta_item(w, "Область проверки", "Связь · " + report.scopeName);
        write_meta_item(w, "Основная модель", *report.hostDocumentName);
    }
    else
        write_meta_item(w, "Область проверки", report.scopeName);
    write_meta_item(w, "Конфигурация", report.name.value());
    w.close_tag("div");
    w.close_tag("section");
}

// В отчёте показываем значение в том виде, в котором его сравнивал модуль.
std::string value_text(const config::prop::ParameterValue& value)
{
    return std::visit([](const auto& v) -> std::string {
        using T = std::decay_t<decltype(v)>;
        if constexpr(std::is_same_v<T, config::prop::ElementId>)
            return std::format("Id {}", v.value());
        else if constexpr(std::is_same_v<T, std::string>)
            return "«" + v + "»";
        else
            return std::format("{}", v);
    }, value);
}

std::string operation_text(const config::Operation& operation)
{
    return std::visit([](const auto& op) -> std::string {
        using T = std::decay_t<decltype(op)>;
        if constexpr(std::is_same_v<T, config::Filled>) return "заполнен";
        if constexpr(std::is_same_v<T, config::Empty>) return "пуст";
        if constexpr(std::is_same_v<T, config::Exists>) return "присутствует";
        if constexpr(std::is_same_v<T, config::Absent>) return "отсутствует";
        if constexpr(std::is_same_v<T, config::Equals>) return "равно " + value_text(op.value);
        if constexpr(std::is_same_v<T, config::Regex>) return "по шаблону " + op.pattern;
        if constexpr(std::is_same_v<T, config::OneOf> || std::is_same_v<T, config::NoOneOf>)
        {
            std::string list;
            for(const auto& item : op.values)
            {
                if(!list.empty()) list += ", ";
                list += value_text(item);
            }
            if constexpr(std::is_same_v<T, config::NoOneOf>)
                return "любое значение, кроме: " + list;
            return "одно из значений: " + list;
        }
    }, operation);
}

std::string condition_text(const config::ParameterCondition& rule)
{
    auto text = rule.name.value() + (rule.owner == config::Owner::Type ? " [тип]" : " [сам элемент]");
    if(rule.guid) text += " (" + rule.guid->to_string() + ")";
    return text + " — " + operation_text(rule.op);
}

std::string_view reason_text(result::IssueReason reason)
{
    using enum result::IssueReason;
    switch(reason)
    {
        case Missing: return "Параметр отсутствует";
        case Empty: return "Параметр не заполнен";
        case UnexpectedPresence: return "Параметр должен отсутствовать";
        case UnexpectedFilled: return "Параметр должен быть пустым";
        case UnexpectedValue: return "Недопустимое значение";
        case RegexMismatch: return "Значение не соответствует шаблону";
    }
    throw std::logic_error("Unknown audit issue reason");
}

// Процент всегда относится к проверкам параметров. Группа без проверок нейтральна.
void write_progress(HtmlWriter& w, const Statistics& stats)
{
    const auto percent = stats.percent();
    if(!percent)
    {
        w.element("span", "Нет проверок", {{"class", "item"}});
        return;
    }
    const bool ok = stats.is_passed();
    w.open_tag("div", {{"class", "container"}, {"title", "Доля успешных проверок параметров"}});
    w.element("div", std::format("{:.1f}%", *percent),
        {{"class", ok ? "percent pass" : "percent fail"}, {"style", std::format("width:{:.4f}%", *percent)}});
    w.close_tag("div");
    w.element("span", ok ? "Успех" : "Ошибки", {{"class", ok ? "item pass" : "item fail"}});
}

void write_count(HtmlWriter& w, std::string_view label, const Statistics& stats)
{
    w.element("span", std::format("{}: {} / {}", label, stats.passed(), stats.total()), {{"class", "item"}});
}

void write_summary(HtmlWriter& w, const result::AuditResult& report)
{
    w.open_tag("section", {{"class", "card"}});
    w.element("h2", "Краткое резюме");
    write_progress(w, report.parameterStats);
    write_count(w, "Группы пройдены", report.groupStats);
    write_count(w, "Элементы прошли", report.elementStats);
    write_count(w, "Проверки параметров пройдены", report.parameterStats);
    w.element("p", std::format("Выбрано групп: {}. Без проверок: {}. Элементы учитываются отдельно в каждой группе.",
        report.groups.size(), report.groups.size() - report.groupStats.total()));
    if(report.message && report.parameterStats.failed())
        w.element("p", report.message->value(), {{"class", "issue-note"}});
    w.close_tag("section");
}

void write_group_info(HtmlWriter& w, const result::GroupResult& group, std::size_t number)
{
    w.open_tag("div", {{"class", "info"}});
    w.element("h2", std::format("{}. {}", number, group.name.value()));
    write_progress(w, group.parameterStats);
    write_count(w, "Элементы прошли", group.elementStats);
    write_count(w, "Проверки пройдены", group.parameterStats);
    if(group.messages.group && group.elementStats.failed())
        w.element("p", group.messages.group->value(), {{"class", "issue-note"}});
    w.element("h3", "Применимо");
    std::string category = group.categories.empty() ? "Все категории" : "";
    for(const auto& selector : group.categories)
    {
        if(!category.empty()) category += " или ";
        if(const auto* id = std::get_if<config::prop::ElementId>(&selector))
            category += std::format("Id категории {}", id->value());
        else
            category += std::get<config::BuiltInCategoryName>(selector).value;
    }
    w.element("p", std::format("{} · {}", group.target == config::Target::Type ? "Типы" : "Экземпляры", category));
    w.element("p", std::format("Кандидатов: {} · После отбора: {}", group.candidateCount, group.elements.size()));
    w.element("h3", "Фильтры");
    if(group.filters.empty()) w.element("p", "Без фильтров");
    for(const auto& filter : group.filters)
        w.element("p", condition_text(filter));

    w.open_tag("details", {{"class", "requirements"}});
    w.element("summary", std::format("Требования ({})", group.requirements.size()));
    w.open_tag("ol");
    for(const auto& rule : group.requirements)
        w.element("li", condition_text(rule.condition));
    w.close_tag("ol");
    w.close_tag("details");
    w.close_tag("div");
}

// Один проход по требованиям и отсортированным нарушениям. Не ищем правила по имени:
// несколько разных условий могут проверять один параметр.
void write_element(HtmlWriter& w, const result::GroupResult& group, const result::ElementResult& element)
{
    const bool passed = element.parameterStats.is_passed();
    w.open_tag("tr", {{"data-row", passed ? "ok" : "bad"}});
    w.element("td", std::to_string(element.id.value()), {{"title", element.uniqueId.to_string()}});
    w.element("td", element.name.value());
    w.open_tag("td");
    if(!passed && group.messages.element)
        w.element("p", group.messages.element->value(), {{"class", "issue-note"}});

    auto issue = element.issues.begin();
    for(std::size_t i = 0; i < group.requirements.size(); ++i)
    {
        const auto& rule = group.requirements[i];
        const auto& name = rule.condition.name.value();
        if(issue == element.issues.end() || issue->requirementIndex != i)
        {
            w.element("span", name, {{"class", "param pass"}});
            continue;
        }

        // Текст ошибки доступен и без JavaScript, в том числе с клавиатуры.
        w.open_tag("details", {{"class", "issue"}});
        w.element("summary", name, {{"class", "param fail"}});
        w.element("p", reason_text(issue->reason));
        w.element("p", "Требование: " + condition_text(rule.condition));
        if(issue->actualValue)
            w.element("p", "Получено: " + value_text(*issue->actualValue));
        else if(issue->reason != result::IssueReason::Missing)
            w.element("p", "Значение не задано");
        if(rule.message) w.element("p", rule.message->value(), {{"class", "issue-note"}});
        w.close_tag("details");
        ++issue;
    }
    w.close_tag("td");
    w.close_tag("tr");
}

void write_elements(HtmlWriter& w, const result::GroupResult& group, std::size_t number)
{
    w.open_tag("div", {{"class", "results"}});
    if(group.elements.empty())
    {
        w.element("div", "Элементы для проверки не найдены.", {{"class", "empty-elements"}});
        w.close_tag("div");
        return;
    }

    const auto id = std::format("elements-{}", number);
    const auto& stats = group.elementStats;
    const bool errors = stats.failed() != 0;
    w.open_tag("details", {{"class", "element-details"}});
    w.element("summary", "Элементы группы", {{"class", "table-summary"}});
    w.open_tag("div", {{"class", "table-filter"}});
    const auto button = [&](std::string_view filter, std::string style, std::string_view label,
                            std::size_t count, bool active)
    {
        if(active) style += " active";
        w.element("button", std::format("{} ({})", label, count),
            {{"type", "button"}, {"class", style}, {"data-filter", filter},
             {"aria-controls", id}, {"aria-pressed", active ? "true" : "false"}});
    };
    button("bad", "filter-btn error", "Ошибки", stats.failed(), errors);
    button("all", "filter-btn", "Все", stats.total(), !errors);
    button("ok", "filter-btn success", "Успешные", stats.passed(), false);
    w.close_tag("div");

    w.element("p", "Нажмите на красный параметр, чтобы увидеть причину нарушения.", {{"class", "hint"}});
    w.open_tag("div", {{"class", "data-table-wrapper"}});
    w.open_tag("table", {{"id", id}, {"class", errors ? "data-table filter-errors" : "data-table"}});
    w.open_tag("thead");
    w.line("<tr><th>Id</th><th>Имя</th><th>Параметры</th></tr>");
    w.close_tag("thead");
    w.open_tag("tbody");
    for(const auto& element : group.elements)
        write_element(w, group, element);
    w.close_tag("tbody");
    w.close_tag("table");
    w.close_tag("div");
    w.close_tag("details");
    w.close_tag("div");
}

void write_document(std::ostream& out, const result::AuditResult& report)
{
    HtmlWriter w(out);
    html::HtmlDocument document(w);
    document.begin("VPlug — аудит параметров · " + report.documentName);
    html::components::write_header(w);
    w.open_tag("main", {{"class", "page"}});
    write_report_header(w, report);
    write_summary(w, report);
    std::size_t number = 0;
    for(const auto& group : report.groups)
    {
        ++number;
        w.open_tag("section", {{"class", "card scope-card"}});
        write_group_info(w, group, number);
        write_elements(w, group, number);
        w.close_tag("section");
    }
    w.close_tag("main");
    document.end();
}
}

void export_html_report(const result::AuditResult& result, const std::filesystem::path& path)
{
    // Записываем рядом с целевым файлом. Заменяем старый отчёт только после успешного close().
    const auto temp = path.parent_path() / std::format("vplug-{:08x}-{:08x}.tmp",
        std::random_device{}(), std::random_device{}());
    std::ofstream file;
    file.exceptions(std::ios::failbit | std::ios::badbit);
    file.open(temp, std::ios::binary);
    try
    {
        write_document(file, result);
        file.close();
        std::filesystem::rename(temp, path);
    }
    catch(...)
    {
        file.exceptions(std::ios::goodbit);
        if(file.is_open()) file.close();
        std::error_code ignored;
        std::filesystem::remove(temp, ignored);
        throw;
    }
}

}
