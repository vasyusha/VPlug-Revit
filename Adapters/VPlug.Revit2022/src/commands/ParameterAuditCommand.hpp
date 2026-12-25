#pragma once

#include "config/audit_config.hpp"
#include "result/audit_result.hpp"

#include <optional>

namespace VPlug 
{
namespace Revit2022
{
namespace Commands
{

void CreateInterfaceCommad(Autodesk::Revit::UI::UIControlledApplication^ application,
                           Autodesk::Revit::UI::RibbonPanel^ panel,
                           System::String^ path);



[Autodesk::Revit::Attributes::TransactionAttribute(
    Autodesk::Revit::Attributes::TransactionMode::ReadOnly)]
public ref class ParameterAuditCommand : Autodesk::Revit::UI::IExternalCommand
{
public:
virtual Autodesk::Revit::UI::Result Execute(
            Autodesk::Revit::UI::ExternalCommandData^ data,
            System::String^% message,
            Autodesk::Revit::DB::ElementSet^ elements);

private:
    /// Основной документ хранит экземпляры связей и не меняется при выборе файла в окне.
    Autodesk::Revit::DB::Document^ hostDoc_;
    /// Модальное окно текущего запуска команды.
    VPlug::UI::ParameterAudit::ParameterAuditWindow^ window_;

    /// Хранилищем владеет Execute до закрытия модального окна.
    std::optional<vplug::modules::parameterAudit::config::AuditConfig>* config_ = nullptr;
    /// Последний завершённый аудит для экспорта в течение текущей сессии окна.
    std::optional<vplug::modules::parameterAudit::result::AuditResult>* report_ = nullptr;

    /// Заменяет конфигурацию и разрешает проверку только после успешной загрузки.
    void OnConfigFileSelected(System::String^ path);
    /// Запускает отбор и проверку по загруженной конфигурации.
    void OnStartAudit();

    /// Экспортирует готовый снимок данных без повторного чтения модели.
    void OnExportHtml(System::String^ path);

    /// Определяет документ для чтения видов, элементов и параметров по выбору пользователя.
    Autodesk::Revit::DB::Document^ GetAuditDocument();

    /// Заново заполняет список 3D-видов при смене модели или связи.
    void LoadViews3D();

    /// Возвращает выбранный 3D-вид или nullptr только для явного выбора всей модели.
    Autodesk::Revit::DB::View3D^ GetSelectedView3D(Autodesk::Revit::DB::Document^ doc);

    /// Освобождает снимок при смене области, групп или конфигурации.
    void ResetReport();

    

};

}
}
}
