#pragma once
#include "CQTest.h"
#include "AngelscriptInclude.h"
#include "Core/AngelscriptEngine.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Blueprint/UserWidget.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"

namespace AngelscriptWidgetViewportTests
{
    struct FViewportRuntime
    {
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        FAngelscriptRuntime Runtime;
        bool Load(FAutomationTestBase& Test, const FString& ClassSource, const FString& HelperSource,
            const FString& AdditionalSource = FString())
        {
            const FString Root = FPaths::ConvertRelativePathToFull(
                FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/restored-widget-viewport") / Id);
            if (!Test.TestTrue(TEXT("Write retained Widget viewport sources"),
                IFileManager::Get().MakeDirectory(*Root, true)
                && FFileHelper::SaveStringToFile(ClassSource, *(Root / TEXT("WidgetClass.as")))
                && FFileHelper::SaveStringToFile(HelperSource, *(Root / TEXT("ViewportHelpers.as")))
                && (AdditionalSource.IsEmpty() || FFileHelper::SaveStringToFile(AdditionalSource, *(Root / TEXT("ViewportControls.as")))))) return false;
            FAngelscriptRuntimeStartupRequest Request{true, true};
            Request.SourceRoots.Add(Root);
            Request.ScriptPackageName = TEXT("/Script/ASWidgetViewport_") + Id;
            Runtime.Start(Request);
            return Test.TestTrue(*Runtime.GetDiagnostic(), Runtime.IsReady());
        }
        bool IsValid() const { return Runtime.IsReady(); }
    };

    inline asIScriptFunction* FindGlobal(FAutomationTestBase& Test, FViewportRuntime& Fixture,
        const TCHAR* Name, const TCHAR* ReturnName, TArrayView<const TCHAR* const> Parameters)
    {
        asIScriptEngine* Engine = Fixture.Runtime.GetScriptEngine();
        if (!Test.TestNotNull(TEXT("Owned viewport SDK"), Engine)) return nullptr;
        asIScriptFunction* Found = nullptr;
        for (asUINT ModuleIndex = 0; ModuleIndex < Engine->GetModuleCount(); ++ModuleIndex)
        {
            asIScriptModule* Module = Engine->GetModuleByIndex(ModuleIndex);
            if (!Module) continue;
            for (asUINT Index = 0; Index < Module->GetFunctionCount(); ++Index)
            {
                asIScriptFunction* Candidate = Module->GetFunctionByIndex(Index);
                if (!Candidate || Candidate->GetObjectType() || FCStringAnsi::Strlen(Candidate->GetNamespace())
                    || !FString(Name).Equals(UTF8_TO_TCHAR(Candidate->GetName()))
                    || Candidate->GetParamCount() != asUINT(Parameters.Num())) continue;
                asDWORD ReturnFlags = 0;
                const int ReturnType = Candidate->GetReturnTypeId(&ReturnFlags);
                bool Matches = ReturnFlags == 0;
                if (FCString::Strcmp(ReturnName, TEXT("void")) == 0) Matches &= ReturnType == asTYPEID_VOID;
                else
                {
                    asITypeInfo* Type = Engine->GetTypeInfoById(ReturnType);
                    Matches &= Type && FString(ReturnName).Equals(UTF8_TO_TCHAR(Type->GetName()));
                }
                for (int32 ParamIndex = 0; Matches && ParamIndex < Parameters.Num(); ++ParamIndex)
                {
                    int TypeId = 0;
                    asDWORD Flags = 0;
                    if (Candidate->GetParam(ParamIndex, &TypeId, &Flags) < 0) { Matches = false; break; }
                    const FString Expected(Parameters[ParamIndex]);
                    if (Expected == TEXT("int")) { Matches &= TypeId == asTYPEID_INT32 && Flags == asTM_CONST; continue; }
                    asITypeInfo* Type = Engine->GetTypeInfoById(TypeId);
                    if (!Type) { Matches = false; break; }
                    if (Expected == TEXT("TSubclassOf<UUserWidget>"))
                    {
                        asITypeInfo* Subtype = Type->GetSubTypeCount() == 1 ? Type->GetSubType(0) : nullptr;
                        Matches &= Flags == (asTM_INREF | asTM_CONST) && FString(UTF8_TO_TCHAR(Type->GetName())).StartsWith(TEXT("TSubclassOf"))
                            && Subtype && FString(UTF8_TO_TCHAR(Subtype->GetName())) == TEXT("UUserWidget");
                    }
                    else Matches &= Flags == 0 && Expected == UTF8_TO_TCHAR(Type->GetName());
                }
                if (!Matches) continue;
                if (Found) { Test.AddError(TEXT("Ambiguous exact viewport helper")); return nullptr; }
                Found = Candidate;
            }
        }
        Test.TestNotNull(*FString::Printf(TEXT("Exact viewport export %s"), Name), Found);
        return Found;
    }

    inline asIScriptFunction* ResolveOriginal(FAutomationTestBase& Test, FViewportRuntime& Fixture, const TCHAR* Declaration)
    {
        if (FString(Declaration) == TEXT("UUserWidget CreateViaBlueprintNamespace(const TSubclassOf<UUserWidget>&, APlayerController)"))
        {
            static const TCHAR* Types[] = {TEXT("TSubclassOf<UUserWidget>"), TEXT("APlayerController")};
            return FindGlobal(Test, Fixture, TEXT("CreateViaBlueprintNamespace"), TEXT("UUserWidget"), MakeArrayView(Types));
        }
        if (FString(Declaration) == TEXT("void AddAndRemoveViaViewportMethods(UUserWidget)"))
        {
            static const TCHAR* Types[] = {TEXT("UUserWidget")};
            return FindGlobal(Test, Fixture, TEXT("AddAndRemoveViaViewportMethods"), TEXT("void"), MakeArrayView(Types));
        }
        Test.AddError(TEXT("Unexpected retained viewport signature"));
        return nullptr;
    }

    inline bool Execute(FAutomationTestBase& Test, FViewportRuntime& Fixture, asIScriptFunction* Function,
        UObject* WorldContext, TFunctionRef<bool(asIScriptContext&)> SetArguments,
        TFunctionRef<void(asIScriptContext&)> ReadResult, bool ExpectException = false)
    {
        if (!Function) return false;
        asIScriptEngine* Engine = Fixture.Runtime.GetScriptEngine();
        FAngelscriptEngine* Owner = FAngelscriptEngine::TryGetByScriptEngine(Engine);
        if (!Test.TestNotNull(TEXT("Exact viewport Runtime owner"), Owner)) return false;
        FAngelscriptEngineScope Scope(*Owner, WorldContext);
        asIScriptContext* Context = Engine->CreateContext();
        if (!Test.TestNotNull(TEXT("Owned viewport execution Context"), Context)) return false;
        ON_SCOPE_EXIT { Context->Release(); };
        if (!Test.TestEqual(TEXT("Prepare viewport helper"), Context->Prepare(Function), int(asSUCCESS)) || !SetArguments(*Context)) return false;
        const int32 State = Context->Execute();
        const FString Exception = UTF8_TO_TCHAR(Context->GetExceptionString() ? Context->GetExceptionString() : "");
        if (ExpectException)
            return Test.TestEqual(*Exception, State, int32(asEXECUTION_EXCEPTION))
                && Test.TestTrue(TEXT("Retained subclass validation exception"), Exception.Contains(TEXT("Class set to TSubclassOf<> was not a child of templated class.")))
                && Test.TestTrue(TEXT("Viewport exception has source line"), Context->GetExceptionLineNumber() > 0);
        if (!Test.TestEqual(*Exception, State, int32(asEXECUTION_FINISHED))) return false;
        ReadResult(*Context);
        return true;
    }
}
