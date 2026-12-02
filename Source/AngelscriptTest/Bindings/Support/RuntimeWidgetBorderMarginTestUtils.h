#pragma once
#include "CQTest.h"
#include "AngelscriptInclude.h"
#include "Core/AngelscriptEngine.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/Package.h"
#include "UObject/UObjectGlobals.h"

namespace AngelscriptWidgetBorderMarginTests
{
    struct FBorderMarginRuntime
    {
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString FixtureName = TEXT("CoverageWidgetBorderMargin_") + Id;
        FAngelscriptRuntime Runtime;
        FString LoadedHelpers;
        bool WriteAndStart(FAutomationTestBase& Test, const FString& Source, const FString& Filename)
        {
            const FString Root = FPaths::ConvertRelativePathToFull(
                FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/restored-widget-border-margin") / Id);
            if (!Test.TestTrue(TEXT("Write retained Widget border/margin disk source"),
                IFileManager::Get().MakeDirectory(*Root, true)
                && FFileHelper::SaveStringToFile(Source, *(Root / Filename)))) return false;
            FAngelscriptRuntimeStartupRequest Request{true, true};
            Request.SourceRoots.Add(Root);
            Request.ScriptPackageName = TEXT("/Script/ASWidgetBorderMargin_") + Id;
            Runtime.Start(Request);
            return true;
        }
        static FString BuildHelpers(const FString& WidgetPath, const FString& Body);
        FString FixtureClassName;
        bool LoadFixtureProgram(FAutomationTestBase& Test, const FString& Body, const TCHAR* ClassSource)
        {
            FixtureClassName = TEXT("UCoverageRuntimeApiWidget");
            const FString Path = GetTransientPackage()->GetPathName() + TEXT(".") + FixtureName;
            LoadedHelpers = BuildHelpers(Path, Body);
            const FString Source = FString(ClassSource) + LoadedHelpers;
            return WriteAndStart(Test, Source, TEXT("WidgetBorderMargin.as"))
                && Test.TestTrue(*Runtime.GetDiagnostic(), Runtime.IsReady());
        }
        bool IsValid() const { return Runtime.IsReady(); }
    };
    struct FScopedRootedObject
    {
        TStrongObjectPtr<UObject> Object;
        explicit FScopedRootedObject(UObject* InObject) : Object(InObject) {}
    };
    struct FExpectedInt { const TCHAR* FunctionDecl; const TCHAR* CaseLabel; int32 Expected; };
    struct FBorderMarginModuleScope
    {
        FBorderMarginRuntime& Program;
        bool Valid;
        FBorderMarginModuleScope(FAutomationTestBase& Test, FBorderMarginRuntime& InProgram, const TCHAR*, const FString& Source)
            : Program(InProgram), Valid(Program.IsValid() && Test.TestEqual(TEXT("Actual fixture path retains complete old helper source"), Source, Program.LoadedHelpers)) {}
        bool IsValid() const { return Valid; }
        FBorderMarginRuntime& GetModule() { return Program; }
    };
    inline UUserWidget* CreateWidgetFixture(FAutomationTestBase& Test, FBorderMarginRuntime& Program, const TCHAR*)
    {
        UClass* Class = Program.Runtime.FindScriptClass(Program.FixtureClassName);
        if (!Test.TestNotNull(TEXT("runtime API widget class should be compiled before fixture creation"), Class)) return nullptr;
        if (!Test.TestTrue(TEXT("runtime API widget class derives UUserWidget"), Class->IsChildOf<UUserWidget>())) return nullptr;
        UUserWidget* Widget = NewObject<UUserWidget>(GetTransientPackage(), Class, FName(Program.FixtureName), RF_Transient);
        if (!Test.TestNotNull(TEXT("runtime API UUserWidget fixture should be created"), Widget)) return nullptr;
        UWidgetTree* Tree = NewObject<UWidgetTree>(Widget, UWidgetTree::StaticClass(), TEXT("WidgetTree"), RF_Transient);
        if (!Test.TestNotNull(TEXT("runtime API UUserWidget fixture should create WidgetTree"), Tree)) return nullptr;
        Widget->WidgetTree = Tree;
        return Widget;
    }
    template<typename T> T* FindWidgetByName(UUserWidget& Widget, const TCHAR* Name)
    {
        if (!Widget.WidgetTree) return nullptr;
        if (T* Found = Cast<T>(Widget.WidgetTree->FindWidget(FName(Name)))) return Found;
        return FindObjectFast<T>(Widget.WidgetTree, FName(Name));
    }
    inline FString BuildScript(const UUserWidget& Widget, const FString& Body)
    { return FBorderMarginRuntime::BuildHelpers(Widget.GetPathName(), Body); }

    inline asIScriptFunction* FindGlobal(FAutomationTestBase& Test, FBorderMarginRuntime& Program,
        const TCHAR* Name, TArrayView<const TCHAR* const> ParameterNames = {})
    {
        asIScriptEngine* Engine = Program.Runtime.GetScriptEngine();
        if (!Test.TestNotNull(TEXT("Owned Widget border/margin SDK"), Engine)) return nullptr;
        asIScriptFunction* Found = nullptr;
        for (asUINT ModuleIndex = 0; ModuleIndex < Engine->GetModuleCount(); ++ModuleIndex)
        {
            asIScriptModule* Module = Engine->GetModuleByIndex(ModuleIndex);
            if (!Module) continue;
            for (asUINT Index = 0; Index < Module->GetFunctionCount(); ++Index)
            {
                asIScriptFunction* Candidate = Module->GetFunctionByIndex(Index);
                asDWORD ReturnFlags = 0;
                if (!Candidate || Candidate->GetObjectType() || Candidate->GetParamCount() != asUINT(ParameterNames.Num())
                    || Candidate->GetReturnTypeId(&ReturnFlags) != asTYPEID_INT32 || ReturnFlags != 0
                    || FCStringAnsi::Strlen(Candidate->GetNamespace()) || FString(Name) != UTF8_TO_TCHAR(Candidate->GetName())) continue;
                bool Matches = true;
                for (int32 ParamIndex = 0; ParamIndex < ParameterNames.Num(); ++ParamIndex)
                {
                    int TypeId = 0; asDWORD Flags = 0;
                    if (Candidate->GetParam(ParamIndex, &TypeId, &Flags) < 0) { Matches = false; break; }
                    const FString Expected(ParameterNames[ParamIndex]);
                    if (Expected == TEXT("bool")) { Matches &= TypeId == asTYPEID_BOOL && Flags == asTM_CONST; continue; }
                    asITypeInfo* Type = Engine->GetTypeInfoById(TypeId);
                    const asDWORD ExpectedFlags = Expected == TEXT("FString") ? (asTM_INREF | asTM_CONST) : 0;
                    Matches &= Type && Expected == UTF8_TO_TCHAR(Type->GetName()) && Flags == ExpectedFlags;
                }
                if (!Matches) continue;
                if (Found) { Test.AddError(TEXT("Ambiguous exact Widget border/margin export")); return nullptr; }
                Found = Candidate;
            }
        }
        Test.TestNotNull(*FString::Printf(TEXT("Exact Widget border/margin export %s"), Name), Found);
        return Found;
    }
    inline bool Execute(FAutomationTestBase& Test, FBorderMarginRuntime& Program, asIScriptFunction* Function,
        TFunctionRef<bool(asIScriptContext&)> SetArguments, int32& Result)
    {
        if (!Function) return false;
        asIScriptEngine* Engine = Program.Runtime.GetScriptEngine();
        FAngelscriptEngine* Owner = FAngelscriptEngine::TryGetByScriptEngine(Engine);
        if (!Test.TestNotNull(TEXT("Exact Widget border/margin Runtime owner"), Owner)) return false;
        FAngelscriptEngineScope Scope(*Owner);
        asIScriptContext* Context = Engine->CreateContext();
        if (!Test.TestNotNull(TEXT("Owned Widget border/margin Context"), Context)) return false;
        ON_SCOPE_EXIT { Context->Release(); };
        if (!Test.TestEqual(TEXT("Prepare Widget border/margin helper"), Context->Prepare(Function), int(asSUCCESS)) || !SetArguments(*Context)) return false;
        const int32 State = Context->Execute();
        const FString Exception = UTF8_TO_TCHAR(Context->GetExceptionString() ? Context->GetExceptionString() : "");
        if (!Test.TestEqual(*Exception, State, int32(asEXECUTION_FINISHED))) return false;
        Result = static_cast<int32>(Context->GetReturnDWord());
        return true;
    }
    inline bool ExecuteBatchAndExpectInt(FAutomationTestBase& Test, FBorderMarginRuntime&,
        FBorderMarginRuntime& Module, TArrayView<const FExpectedInt> Cases)
    {
        bool Passed = true;
        for (const FExpectedInt& Case : Cases)
        {
            FString Name(Case.FunctionDecl);
            if (!Name.RemoveFromStart(TEXT("int ")) || !Name.RemoveFromEnd(TEXT("()")))
            { Test.AddError(TEXT("Unexpected retained Widget border/margin signature")); return false; }
            int32 Result = INDEX_NONE;
            const bool Executed = Execute(Test, Module, FindGlobal(Test, Module, *Name), [](asIScriptContext&) { return true; }, Result);
            Passed = Executed && Passed;
            if (!Executed) continue;
            Passed = Test.TestEqual(Case.CaseLabel, Result, Case.Expected) && Passed;
            Test.AddInfo(FString::Printf(TEXT("Retained Widget border/margin [%s] Result=%d Expected=%d"), Case.FunctionDecl, Result, Case.Expected));
        }
        return Passed;
    }

    inline bool ExecuteAndExpectInt(FAutomationTestBase& Test, FBorderMarginRuntime& Engine, FBorderMarginRuntime& Module, const TCHAR* Declaration, const TCHAR* Label, int32 Expected)
    {
        const FExpectedInt Case{Declaration, Label, Expected};
        return ExecuteBatchAndExpectInt(Test, Engine, Module, MakeArrayView(&Case, 1));
    }

}

namespace AngelscriptWidgetBorderMarginTests
{
    inline FString FBorderMarginRuntime::BuildHelpers(const FString& WidgetPath, const FString& Body)
    {
        FString Script = TEXT(R"AS(
			UUserWidget GetFixture()
			{
				return Cast<UUserWidget>(FindObject("__WIDGET_PATH__"));
			}

			UWidget MakeWidget(TSubclassOf<UWidget> WidgetClass, FName WidgetName)
			{
				UUserWidget Widget = GetFixture();
				if (Widget == nullptr)
				{
					return nullptr;
				}

				return Widget.ConstructWidget(WidgetClass, WidgetName);
			}

			__BODY__
			)AS");
        FString Escaped = WidgetPath;
        Escaped.ReplaceInline(TEXT("\\"), TEXT("\\\\"));
        Escaped.ReplaceInline(TEXT("\""), TEXT("\\\""));
        Script.ReplaceInline(TEXT("__WIDGET_PATH__"), *Escaped);
        Script.ReplaceInline(TEXT("__BODY__"), *Body);
        return Script;
    }

}
