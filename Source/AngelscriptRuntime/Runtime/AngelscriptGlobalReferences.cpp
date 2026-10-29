#include "Runtime/AngelscriptGlobalReferences.h"
#include "Core/AngelscriptType.h"
#include "UObject/Class.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"
#include "StartAngelscriptHeaders.h"
#include "as_scriptengine.h"
#include "as_definitions.h"
#include "as_property.h"
#include "as_typeinfo.h"
#include "as_vm_object.h"
#include "EndAngelscriptHeaders.h"

bool FAngelscriptGlobalReferences::Prepare(asCScriptEngine& Engine, FString& OutDiagnostic)
{
    check(IsInGameThread());
    // Called after reflected types link and before any global initializer or CDO executes.
    // Allocating metadata and resolving adapters must never happen on a GC worker.
    // Match InitializeScriptGlobals: APV2 globals belong to frozen definitions,
    // not the dormant legacy asCModule::scriptGlobalsList collection.
    for (const asCDefinitions* Set : Engine.GetRegisteredDefinitions())
    {
        for (const asCGlobalProperty* Global : Set->GetGlobals())
        {
            if (Global->IsNativeDeclaration()) continue;
            asCTypeInfo* Info = Global->type.GetTypeInfo();
            if (!Info || !(Info->GetFlags() & asOBJ_VALUE) || PropertyLayouts.Contains(Info)) continue;
            const FAngelscriptTypeUsage Usage = FAngelscriptTypeUsage::FromDataType(Global->type);
            if (!Usage.IsValid() || !Usage.HasReferences()) continue;
            if (!Usage.CanCreateProperty())
            {
                OutDiagnostic = FString::Printf(TEXT("Cannot describe global references for %s"), UTF8_TO_TCHAR(Info->GetName()));
                return false;
            }
            TStrongObjectPtr<UScriptStruct> Layout(NewObject<UScriptStruct>(GetTransientPackage(), NAME_None, RF_Transient));
            FAngelscriptType::FPropertyParams Params;
            Params.Struct = Layout.Get(); Params.Outer = Layout.Get(); Params.PropertyName = TEXT("Value");
            FProperty* Property = Usage.CreateProperty(Params);
            if (!Property)
            {
                OutDiagnostic = FString::Printf(TEXT("Could not create global reference property for %s"), UTF8_TO_TCHAR(Info->GetName()));
                return false;
            }
            Layout->AddCppProperty(Property);
            Layout->StaticLink(true);
            check(Property->GetOffset_ForInternal() == 0);
            PropertyLayouts.Add(Info, MoveTemp(Layout));
        }
    }
    return true;
}

void FAngelscriptGlobalReferences::Collect(asCScriptEngine& Engine,
    const FAngelscriptTypeDatabase& Database, FReferenceCollector& Collector) const
{
    Engine.VisitScriptGlobalStorage([&](const asCDataType& Type, void* Storage)
    {
        asCTypeInfo* Info = Type.GetTypeInfo();
        if (!Info) return;
        if (const auto* Layout = PropertyLayouts.Find(Info))
        {
            // UE traverses arrays, maps, sets and nested struct reference collectors.
            // The storage visitor excludes unconstructed or retired value cells.
            Collector.AddPropertyReferencesWithStructARO(Layout->Get(), Storage);
            return;
        }
        if (!(Info->flags & asOBJ_REF) || !*static_cast<void**>(Storage)) return;
        bool IsUObject = false;
        if (Info->flags & asOBJ_SCRIPT_OBJECT) IsUObject = Info->GetUserData() != nullptr;
        else
        {
            const auto* Found = Database.TypesByAngelscriptName.Find(UTF8_TO_TCHAR(Info->GetName()));
            IsUObject = Found && (*Found)->IsObjectPointer();
        }
        if (IsUObject && !asVmHeaderFromPayload(*static_cast<void**>(Storage)))
            Collector.AddReferencedObject(*static_cast<UObject**>(Storage));
    });
}
