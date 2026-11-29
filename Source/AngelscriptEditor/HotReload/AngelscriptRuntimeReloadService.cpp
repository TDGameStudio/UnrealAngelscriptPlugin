#include "HotReload/AngelscriptRuntimeReloadService.h"
#include "HotReload/ClassReloadHelper.h"
#include "ClassGenerator/ASClass.h"
#include "ClassGenerator/ASStruct.h"
#include "Core/AngelscriptEngine.h"
#include "K2Node_BreakStruct.h"
#include "K2Node_MakeStruct.h"
#include "K2Node_SetFieldsInStruct.h"
#include "UObject/GCObject.h"
#include "UObject/UObjectIterator.h"

namespace
{
    // Each request has its own maps and handles. No retained global extension is
    // registered, and another Runtime cannot consume this request's replacements.
    class FRuntimeReloadSession final : public IAngelscriptRuntimeReloadSession, public FGCObject
    {
    public:
        explicit FRuntimeReloadSession(FAngelscriptEngine& InContext) : Context(InContext)
        {
            StructHandle = Context.GetOnStructReload().AddLambda([this](UScriptStruct* Old, UScriptStruct* New)
            {
                if (Old && New) State.ReloadStructs.Add(Old, New);
                Retain(Old); Retain(New);
                State.bRefreshAllActions = true;
            });
            ClassHandle = Context.GetOnClassReload().AddLambda([this](UClass* Old, UClass* New)
            {
                if (Old && New) State.ReloadClasses.Add(Old, New);
                if (New) State.NewClasses.Add(New);
                Retain(Old); Retain(New);
                State.bRefreshClassViewerHierarchy = true;
                State.bRefreshAllActions |= (Old && (Old->HasAnyClassFlags(CLASS_Interface) || Old->Interfaces.Num() > 0))
                    || (New && (New->HasAnyClassFlags(CLASS_Interface) || New->Interfaces.Num() > 0));
                State.bReloadedVolume |= New && New->IsChildOf(AVolume::StaticClass());
            });
            DelegateHandle = Context.GetOnDelegateReload().AddLambda([this](UDelegateFunction* Old, UDelegateFunction* New)
            {
                if (Old && New) State.ReloadDelegates.Add(Old, New);
                if (New) State.NewDelegates.Add(New);
                Retain(Old); Retain(New);
                State.bRefreshAllActions = true;
            });
            AssetHandle = Context.GetOnLiteralAssetReload().AddLambda([this](UObject* Old, UObject* New)
            {
                State.ReloadAssets.Add(Old, New);
                Retain(Old); Retain(New);
            });
            EnumChangedHandle = Context.GetOnEnumChanged().AddLambda([this](UEnum* Enum, const TArray<TPair<FName, int64>>&)
            {
                State.ReloadEnums.Add(Enum); Retain(Enum);
            });
            EnumCreatedHandle = Context.GetOnEnumCreated().AddLambda([this](UEnum* Enum)
            {
                State.NewEnums.Add(Enum); Retain(Enum);
            });
            FullHandle = Context.GetOnFullReload().AddLambda([this]() { State.PerformReinstance(Context); });
            PostHandle = Context.GetOnPostReload().AddLambda([this](bool bFullReload)
            {
                if (GEngine)
                {
                    auto& Database = FBlueprintActionDatabase::Get();
                    if (State.bRefreshAllActions) Database.RefreshAll();
                    else
                    {
                        for (const auto& Pair : State.ReloadClasses) Database.RefreshClassActions(Pair.Key);
                        for (UClass* Class : State.NewClasses) Database.RefreshClassActions(Class);
                    }
                    FComponentTypeRegistry::Get().Invalidate();
                }
                if (GEditor)
                {
                    if (bFullReload) GEditor->BroadcastBlueprintCompiled();
                    else if (State.bRefreshClassViewerHierarchy) GEditor->BroadcastClassPackageLoadedOrUnloaded();
                    if (State.bReloadedVolume)
                    {
                        UWorld* World = GEditor->GetEditorWorldContext().World();
                        if (World && GEngine)
                        {
                            ULevel* Level = World->GetCurrentLevel();
                            GEngine->Exec(World, TEXT("MAP REBUILD ALLVISIBLE"));
                            if (IsValid(Level) && World->GetLevels().Contains(Level)) World->SetCurrentLevel(Level);
                        }
                    }
                }
            });
        }
        ~FRuntimeReloadSession() override
        {
            Context.GetOnStructReload().Remove(StructHandle);
            Context.GetOnClassReload().Remove(ClassHandle);
            Context.GetOnDelegateReload().Remove(DelegateHandle);
            Context.GetOnLiteralAssetReload().Remove(AssetHandle);
            Context.GetOnEnumChanged().Remove(EnumChangedHandle);
            Context.GetOnEnumCreated().Remove(EnumCreatedHandle);
            Context.GetOnFullReload().Remove(FullHandle);
            Context.GetOnPostReload().Remove(PostHandle);
        }
        void AddReferencedObjects(FReferenceCollector& Collector) override { Collector.AddReferencedObjects(Objects); }
        FString GetReferencerName() const override { return TEXT("AngelscriptRuntimeReloadSession"); }
    private:
        void Retain(UObject* Object) { if (Object) Objects.AddUnique(Object); }
        FAngelscriptEngine& Context;
        FClassReloadHelper::FReloadState State;
        TArray<TObjectPtr<UObject>> Objects;
        FDelegateHandle StructHandle, ClassHandle, DelegateHandle, AssetHandle;
        FDelegateHandle EnumChangedHandle, EnumCreatedHandle, FullHandle, PostHandle;
    };
}

TUniquePtr<IAngelscriptRuntimeReloadSession> FAngelscriptRuntimeReloadService::BeginReload(
    FAngelscriptEngine& Context, FString& Diagnostic)
{
    check(IsInGameThread());
    if (!GEditor || GEditor->PlayWorld || GEditor->IsSimulateInEditorInProgress())
    {
        Diagnostic = TEXT("Structural source reload requires an initialized Editor outside PIE/SIE.");
        return {};
    }
    return MakeUnique<FRuntimeReloadSession>(Context);
}

void FAngelscriptRuntimeReloadService::NotifyRuntimeStopped(UPackage* ScriptPackage)
{
    check(IsInGameThread());
    FBlueprintActionDatabase* Database = FBlueprintActionDatabase::TryGet();
    if (!Database) return;
    UPackage* TransientPkg = GetTransientPackage();
    for (TObjectIterator<UASStruct> It; It; ++It)
    {
        UASStruct* Struct = *It;
        if (Struct && (Struct->ScriptType == nullptr
            || Struct->GetOutermost() == TransientPkg
            || (ScriptPackage != nullptr && Struct->GetOutermost() == ScriptPackage)))
        {
            Database->ClearAssetActions(Struct);
        }
    }
    Database->ClearAssetActions(UK2Node_MakeStruct::StaticClass());
    Database->ClearAssetActions(UK2Node_BreakStruct::StaticClass());
    Database->ClearAssetActions(UK2Node_SetFieldsInStruct::StaticClass());
    for (TObjectIterator<UASClass> It; It; ++It)
    {
        UASClass* Class = *It;
        if (Class && (Class->OwnerScriptEngine == nullptr
            || Class->GetOutermost() == TransientPkg
            || (ScriptPackage != nullptr && Class->GetOutermost() == ScriptPackage)))
        {
            Database->ClearAssetActions(Class);
        }
    }
}
