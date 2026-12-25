#include "commands/ParameterAuditCommand.hpp"

using namespace System;

using namespace Autodesk::Revit::UI;

namespace VPlug 
{
namespace Revit2022
{

public ref class Application : IExternalApplication
{
public:

    // На старте создаём только вкладку и кнопку. Чтение модели выполняется в команде.
    virtual Result OnStartup(UIControlledApplication^ application)
    {
        try
        {
            application->CreateRibbonTab("VPlug");
        }
        catch (Exception^)
        {
            return Result::Failed;
        }

        String^ path = Reflection::Assembly::GetExecutingAssembly()->Location;

        RibbonPanel^ panel_audit = application->CreateRibbonPanel("VPlug", "Аудит");

        Commands::CreateInterfaceCommad(application, panel_audit, path);

        return Result::Succeeded;
    }

    virtual Result OnShutdown(UIControlledApplication^)
    {
        return Result::Succeeded;
    }
    };
}
}
