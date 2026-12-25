#include "ParameterAuditCommand.hpp"
#include "../revit/DocumentAccess.hpp"
#include "../revit/ElementQuery.hpp"
#include "../revit/ElementReader.hpp"
#include "audit/audit_element.hpp"
#include "report/html/audit_html_report.hpp"
#include "../revit/RevitParameterReader.hpp"

#include "config/json/load_audit_config_json.hpp"
#include "rules/matches_filters.hpp"
#include "interop/FilePath.hpp"
#include "interop/Utf8.hpp"

#include "logging/file_logger.hpp"

#include <chrono>
#include <utility>

using namespace System;

using namespace Autodesk::Revit::UI;
using namespace Autodesk::Revit::DB;

namespace VPlug
{
namespace Revit2022
{
namespace Commands
{

void CreateInterfaceCommad(UIControlledApplication^ application, RibbonPanel^ panel, System::String^ path)
{
    PushButtonData^ btn_ParameterAudit = 
        gcnew PushButtonData
        (
            "parameterAudit",
            "Аудит параметров",
            path,
            "VPlug.Revit2022.Commands.ParameterAuditCommand"
        );

    // Оба размера для ленты Revit получаем из общего ресурса VPlug.UI.
    btn_ParameterAudit->LargeImage = VPlug::UI::Common::RibbonIcons::ParameterAuditLarge;
    btn_ParameterAudit->Image = VPlug::UI::Common::RibbonIcons::ParameterAuditSmall;
    panel->AddItem(btn_ParameterAudit);
}

namespace module = ::vplug::modules::parameterAudit;

void ParameterAuditCommand::OnConfigFileSelected(String^ path)
{
    if(config_ == nullptr || report_ == nullptr)
        return;

    window_->SetConfigReady(false);
    config_->reset();
    window_->AppendLog(L"Путь конфигурации: " + path);

    try
    {
        config_->emplace(module::config::json::load_audit_config(Interop::ToFilePath(path)));
        System::Collections::Generic::Dictionary<System::String^, System::String^>^ data_group 
            = gcnew System::Collections::Generic::Dictionary<System::String^, System::String^>();

        for(const auto& group : config_->value().groups)
        {
            data_group->Add(Interop::FromUtf8(group.id), Interop::FromUtf8(group.name.value()));
        }

        window_->SetGroupsSelection(data_group);
        window_->SetConfigReady(true);
        window_->AppendLog(L"Загружена конфигурация: " + Interop::FromUtf8(config_->value().name.value()));
    }
    catch(const std::exception& error)
    {
        config_->reset();
        window_->SetConfigReady(false);
        window_->ShowFailure(L"Ошибка загрузки: " + Interop::FromUtf8(error.what()));
    }
    catch(Exception^ error)
    {
        config_->reset();
        window_->SetConfigReady(false);
        window_->ShowFailure(L"Ошибка загрузки: " + error->Message);
    }
}

void ParameterAuditCommand::OnStartAudit()
{
    if(config_ == nullptr || report_ == nullptr || !config_->has_value())
        return;

    const auto& config = config_->value();
    const auto checkedAt = std::chrono::system_clock::now();
    const auto started = std::chrono::steady_clock::now();
    String^ context = L"Подготовка";
    try
    {
        // ID вида и элементов принадлежат выбранной модели. Все группы читают один документ.
        auto doc = GetAuditDocument();
        auto view = GetSelectedView3D(doc);
        auto viewId = view == nullptr ? nullptr : view->Id;
        String^ scope = view == nullptr ? L"Вся модель" :
            String::Format(L"3D-вид «{0}» (ID {1})", view->Name, viewId->IntegerValue);
        window_->AppendLog(L"Проверяемая модель: " + doc->Title);
        String^ source = doc->IsLinked ? L"Связь" : L"Основная модель";
        window_->AppendLog(L"Область проверки: " + source + L" · " + scope);
        module::result::AuditResult report{
            .name = config.name,
            .message = config.message,
            .documentName = Interop::ToUtf8(doc->Title),
            .documentPath = Interop::ToUtf8(doc->PathName),
            .checkedBy = Interop::ToUtf8(doc->Application->Username),
            .checkedAt = checkedAt,
            .scopeName = Interop::ToUtf8(scope),
            .hostDocumentName = doc->IsLinked ? std::optional{Interop::ToUtf8(hostDoc_->Title)} : std::nullopt
        };

        for(const auto& group : config.groups)
        {
            if(!window_->IsGroupSelected(Interop::FromUtf8(group.id)))
                continue;

            context = Interop::FromUtf8(group.name.value());
            module::result::GroupResult groupResult(group);

            // Один проход по кандидатам. Чтение данных элемента откладываем до отбора.
            auto collector = Revit::CreateElementCollector(doc, group.target, group.categories, viewId);
            if(collector == nullptr)
            {
                // На выбранном виде нет экземпляров с типом в этой категории.
                report.add_group(std::move(groupResult));
                continue;
            }
            try
            {
                for each(Autodesk::Revit::DB::Element^ element in collector)
                {
                    ++groupResult.candidateCount;
                    Revit::RevitParameterReader reader(element);
                    if(!module::rules::matches_filters(reader, group.filters))
                        continue;

                    const auto nativeElement = Revit::ReadElement(element);
                    groupResult.add_element(module::audit::audit_element(nativeElement, reader, group));
                }
            }
            finally
            {
                delete collector;
            }
            report.add_group(std::move(groupResult));
        }
        report.durationSeconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
        // Выводим только завершённый отчёт, чтобы не показать частичные итоги при ошибке.
        for(const auto& group : report.groups)
        {
            auto name = Interop::FromUtf8(group.name.value());
            window_->AddGroupResult(name, group.elementStats.total(), group.elementStats.failed());
            auto summary = gcnew Text::StringBuilder("");
            summary->AppendFormat(L"{0} [{1}]\n", name, Interop::FromUtf8(group.id));
            summary->AppendFormat(L"Кандидатов: {0}, фильтров: {1}\n", group.candidateCount, group.filters.size());
            summary->AppendFormat(L"Проверено элементов: {0}, с нарушениями: {1}\n",
                group.elementStats.total(), group.elementStats.failed());
            summary->AppendFormat(L"Проверок параметров: {0}, нарушений: {1}",
                group.parameterStats.total(), group.parameterStats.failed());
            window_->AppendLog(summary->ToString());
        }
        window_->AppendLog(String::Format(L"Групп: {0}. Время проверки: {1:F3} с.",
            report.groups.size(), report.durationSeconds));

        // Передаём владение без копирования векторов элементов и нарушений.
        report_->emplace(std::move(report));
        window_->AuditCompleted(report_->value().durationSeconds);
    }
    catch(const std::exception& error)
    {
        window_->ShowFailure(context + L" — ошибка проверки: " + Interop::FromUtf8(error.what()));
    }
    catch(Exception^ error)
    {
        window_->ShowFailure(context + L" — ошибка проверки: " + error->Message);
    }
}

// Сохранение не изменяет данные аудита. После ошибки можно выбрать другой файл.
void ParameterAuditCommand::OnExportHtml(String^ path)
{
    if(report_ == nullptr || !report_->has_value())
    {
        window_->ShowFailure(L"Сначала выполните проверку.");
        return;
    }
    try
    {
        module::report::export_html_report(report_->value(), Interop::ToFilePath(path));
        window_->ReportSaved(path);
    }
    catch(const std::exception& error)
    {
        window_->ShowFailure(L"Не удалось сохранить отчёт. Проверьте путь и права записи.\n"
            + path + L"\n" + Interop::FromUtf8(error.what()));
    }
    catch(Exception^ error)
    {
        window_->ShowFailure(L"Ошибка сохранения отчёта: " + error->Message);
    }
}

Result ParameterAuditCommand::Execute(
    ExternalCommandData^ commandData, System::String^%, Autodesk::Revit::DB::ElementSet^)
{
    vplug::logging::FileLogger logger;
    logger.Info(Interop::ToUtf8(L"Запуск аудита параметров."));

    window_ = gcnew VPlug::UI::ParameterAudit::ParameterAuditWindow();

    // WPF передаёт пути, нативная часть читает конфигурацию и формирует отчёт.
    window_->ConfigFileSelected += gcnew System::Action<System::String^>(
        this, &ParameterAuditCommand::OnConfigFileSelected);

    window_->ResultsInvalidated += gcnew System::Action(this, &ParameterAuditCommand::ResetReport);
    window_->StartAudit += gcnew System::Action(this, &ParameterAuditCommand::OnStartAudit);

    window_->ExportHtmlRequested += gcnew System::Action<String^>(this, &ParameterAuditCommand::OnExportHtml);

    window_->ModelChanged += gcnew System::Action(this, &ParameterAuditCommand::LoadViews3D);

    hostDoc_ = Revit::GetActiveDocument(commandData->Application);
    if(hostDoc_ == nullptr)
        return Result::Cancelled;

    auto helper = gcnew System::Windows::Interop::WindowInteropHelper(window_);
    helper->Owner = commandData->Application->MainWindowHandle;

    // Обработчики работают синхронно внутри ShowDialog. Хранилищами владеет стек Execute.
    std::optional<module::config::AuditConfig> configStorage;
    std::optional<module::result::AuditResult> reportStorage;
    config_ = &configStorage;
    report_ = &reportStorage;

    try
    {
        window_->AppendLog(L"Основная модель: " + hostDoc_->Title);
        try
        {
            window_->SetLinkedModels(Revit::GetLoadedLinks(hostDoc_));
        }
        catch(Exception^ error)
        {
            // Ошибка чтения связей не должна блокировать аудит основного файла.
            window_->SetLinkedModels(gcnew System::Collections::Generic::Dictionary<int, String^>());
            window_->AppendLog(L"Не удалось получить связи: " + error->Message);
        }
        LoadViews3D();
        window_->ShowDialog();
    }
    finally
    {
        report_ = nullptr;
        config_ = nullptr;
    }

    return Result::Succeeded;
}

void ParameterAuditCommand::ResetReport()
{
    if(report_ != nullptr)
        report_->reset();
}

// Проверяем вид и при построении списка, и перед запуском. Шаблон не задаёт область поиска.
static bool CanAuditView(Document^ doc, View3D^ view)
{
    return view != nullptr && !view->IsTemplate &&
        FilteredElementCollector::IsViewValidForElementIteration(doc, view->Id);
}

Document^ ParameterAuditCommand::GetAuditDocument()
{
    const int linkId = window_->SelectedLinkId;
    return linkId == 0 ? hostDoc_ : Revit::GetLinkedDocument(hostDoc_, linkId);
}

View3D^ ParameterAuditCommand::GetSelectedView3D(Document^ doc)
{
    const int id = window_->SelectedViewId;
    if(id == 0)
        return nullptr;

    auto view = dynamic_cast<View3D^>(doc->GetElement(gcnew ElementId(id)));
    if(!CanAuditView(doc, view))
        throw gcnew InvalidOperationException(L"Выбранный 3D-вид недоступен. Выберите другой вид.");

    return view;
}

void ParameterAuditCommand::LoadViews3D()
{
    try
    {
        auto doc = GetAuditDocument();
        auto data = gcnew System::Collections::Generic::Dictionary<int, String^>();
        auto collector = gcnew FilteredElementCollector(doc);
        try
        {
            collector->OfClass(View3D::typeid);
            for each(View3D^ view in collector)
            {
                if(CanAuditView(doc, view))
                    data->Add(view->Id->IntegerValue, view->Name);
            }
        }
        finally
        {
            delete collector;
        }

        window_->SetVerificationArea(data);
    }
    catch(Exception^ error)
    {
        window_->ShowFailure(L"Не удалось получить виды модели: " + error->Message);
    }
}

}
}
}

