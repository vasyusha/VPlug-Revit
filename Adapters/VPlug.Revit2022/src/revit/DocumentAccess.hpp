#pragma once

namespace VPlug::Revit2022::Revit
{

/// Основной документ, из которого запущена команда.
Autodesk::Revit::DB::Document^ GetActiveDocument(
	Autodesk::Revit::UI::UIApplication^ uiApp);

/// Ключ — ID одного экземпляра связи, значение — имя файла для выбора в WPF.
System::Collections::Generic::Dictionary<int, System::String^>^ GetLoadedLinks(
    Autodesk::Revit::DB::Document^ host);

/// Возвращает документ загруженной связи. При потере связи запрещает переход на основную модель.
Autodesk::Revit::DB::Document^ GetLinkedDocument(Autodesk::Revit::DB::Document^ host, int instanceId);

}