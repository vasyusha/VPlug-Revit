#include "DocumentAccess.hpp"

using namespace System;
using namespace System::Collections::Generic;

using namespace Autodesk::Revit::DB;
using namespace Autodesk::Revit::UI;

namespace VPlug::Revit2022::Revit
{

Document^ GetActiveDocument(UIApplication^ uiApp)
{
	if(uiApp == nullptr)
		return nullptr;

	auto uiDocument = uiApp->ActiveUIDocument;

	if(uiDocument == nullptr)
		return nullptr;

	return uiDocument->Document;
}

Dictionary<int, String^>^ GetLoadedLinks(Document^ host)
{
    auto links = gcnew Dictionary<int, String^>();
    auto collector = gcnew FilteredElementCollector(host);
    try
    {
        collector->OfClass(RevitLinkInstance::typeid);

        // Один файл может быть размещён несколько раз. Аудит выполняется в самом файле один раз.
        auto seenTypes = gcnew Dictionary<int, bool>();
        for each(RevitLinkInstance^ instance in collector)
        {
            auto typeId = instance->GetTypeId();
            if(seenTypes->ContainsKey(typeId->IntegerValue) || !RevitLinkType::IsLoaded(host, typeId))
                continue;

            auto link = instance->GetLinkDocument();
            if(link == nullptr || !link->IsValidObject)
                continue;

            seenTypes->Add(typeId->IntegerValue, true);
            links->Add(instance->Id->IntegerValue, link->Title);
        }
    }
    finally
    {
        delete collector;
    }
    return links;
}

Document^ GetLinkedDocument(Document^ host, int instanceId)
{
    auto instance = dynamic_cast<RevitLinkInstance^>(host->GetElement(gcnew ElementId(instanceId)));
    auto link = instance == nullptr ? nullptr : instance->GetLinkDocument();
    if(link == nullptr || !link->IsValidObject)
        throw gcnew InvalidOperationException(L"Связанный файл недоступен. Проверьте загрузку связи в Revit.");

    return link;
}

}

