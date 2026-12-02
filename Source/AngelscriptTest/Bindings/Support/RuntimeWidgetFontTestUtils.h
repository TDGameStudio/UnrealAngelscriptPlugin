#pragma once
#include "CQTest.h"
#include "AngelscriptInclude.h"
#include "Core/AngelscriptEngine.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/TextBlock.h"
#include "Fonts/SlateFontInfo.h"
#include "UObject/UnrealType.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/Package.h"
#include "UObject/UObjectGlobals.h"

namespace AngelscriptWidgetFontTests
{
    struct FFontRuntime
    {
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString FixtureName = TEXT("CoverageWidgetFont_") + Id;
        FAngelscriptRuntime Runtime;
        FString LoadedHelpers;
        static FString BuildOriginalFontBody();
        static uint32 OriginalOptionalMask();
        bool LoadOriginalFixtureProgram(FAutomationTestBase& Test, const TCHAR* ClassSource)
        {
            const FString Body = BuildOriginalFontBody();
            return Test.TestFalse(TEXT("Original reflected font source generated"), Body.IsEmpty()) && LoadFixtureProgram(Test, Body, ClassSource);
        }
        bool WriteAndStart(FAutomationTestBase& Test, const FString& Source, const FString& Filename)
        {
            const FString Root = FPaths::ConvertRelativePathToFull(
                FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/restored-widget-font") / Id);
            if (!Test.TestTrue(TEXT("Write retained Widget font disk source"),
                IFileManager::Get().MakeDirectory(*Root, true)
                && FFileHelper::SaveStringToFile(Source, *(Root / Filename)))) return false;
            FAngelscriptRuntimeStartupRequest Request{true, true};
            Request.SourceRoots.Add(Root);
            Request.ScriptPackageName = TEXT("/Script/ASWidgetFont_") + Id;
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
            return WriteAndStart(Test, Source, TEXT("WidgetFont.as"))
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
    struct FFontModuleScope
    {
        FFontRuntime& Program;
        bool Valid;
        FFontModuleScope(FAutomationTestBase& Test, FFontRuntime& InProgram, const TCHAR*, const FString& Source)
            : Program(InProgram), Valid(Program.IsValid() && Test.TestEqual(TEXT("Actual fixture path retains complete old helper source"), Source, Program.LoadedHelpers)) {}
        bool IsValid() const { return Valid; }
        FFontRuntime& GetModule() { return Program; }
    };
    inline UUserWidget* CreateWidgetFixture(FAutomationTestBase& Test, FFontRuntime& Program, const TCHAR*)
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
    { return FFontRuntime::BuildHelpers(Widget.GetPathName(), Body); }

    inline asIScriptFunction* FindGlobal(FAutomationTestBase& Test, FFontRuntime& Program,
        const TCHAR* Name, TArrayView<const TCHAR* const> ParameterNames = {})
    {
        asIScriptEngine* Engine = Program.Runtime.GetScriptEngine();
        if (!Test.TestNotNull(TEXT("Owned Widget font SDK"), Engine)) return nullptr;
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
                if (Found) { Test.AddError(TEXT("Ambiguous exact Widget font export")); return nullptr; }
                Found = Candidate;
            }
        }
        Test.TestNotNull(*FString::Printf(TEXT("Exact Widget font export %s"), Name), Found);
        return Found;
    }
    inline bool Execute(FAutomationTestBase& Test, FFontRuntime& Program, asIScriptFunction* Function,
        TFunctionRef<bool(asIScriptContext&)> SetArguments, int32& Result)
    {
        if (!Function) return false;
        asIScriptEngine* Engine = Program.Runtime.GetScriptEngine();
        FAngelscriptEngine* Owner = FAngelscriptEngine::TryGetByScriptEngine(Engine);
        if (!Test.TestNotNull(TEXT("Exact Widget font Runtime owner"), Owner)) return false;
        FAngelscriptEngineScope Scope(*Owner);
        asIScriptContext* Context = Engine->CreateContext();
        if (!Test.TestNotNull(TEXT("Owned Widget font Context"), Context)) return false;
        ON_SCOPE_EXIT { Context->Release(); };
        if (!Test.TestEqual(TEXT("Prepare Widget font helper"), Context->Prepare(Function), int(asSUCCESS)) || !SetArguments(*Context)) return false;
        const int32 State = Context->Execute();
        const FString Exception = UTF8_TO_TCHAR(Context->GetExceptionString() ? Context->GetExceptionString() : "");
        if (!Test.TestEqual(*Exception, State, int32(asEXECUTION_FINISHED))) return false;
        Result = static_cast<int32>(Context->GetReturnDWord());
        return true;
    }
    inline bool ExecuteBatchAndExpectInt(FAutomationTestBase& Test, FFontRuntime&,
        FFontRuntime& Module, TArrayView<const FExpectedInt> Cases)
    {
        bool Passed = true;
        for (const FExpectedInt& Case : Cases)
        {
            FString Name(Case.FunctionDecl);
            if (!Name.RemoveFromStart(TEXT("int ")) || !Name.RemoveFromEnd(TEXT("()")))
            { Test.AddError(TEXT("Unexpected retained Widget font signature")); return false; }
            int32 Result = INDEX_NONE;
            const bool Executed = Execute(Test, Module, FindGlobal(Test, Module, *Name), [](asIScriptContext&) { return true; }, Result);
            Passed = Executed && Passed;
            if (!Executed) continue;
            Passed = Test.TestEqual(Case.CaseLabel, Result, Case.Expected) && Passed;
            Test.AddInfo(FString::Printf(TEXT("Retained Widget font [%s] Result=%d Expected=%d"), Case.FunctionDecl, Result, Case.Expected));
        }
        return Passed;
    }

    inline bool ExecuteAndExpectInt(FAutomationTestBase& Test, FFontRuntime& Engine, FFontRuntime& Module, const TCHAR* Declaration, const TCHAR* Label, int32 Expected)
    {
        const FExpectedInt Case{Declaration, Label, Expected};
        return ExecuteBatchAndExpectInt(Test, Engine, Module, MakeArrayView(&Case, 1));
    }

}

namespace AngelscriptWidgetFontTests
{
    inline FString FFontRuntime::BuildHelpers(const FString& WidgetPath, const FString& Body)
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

namespace AngelscriptWidgetFontTests
{
	inline void ReplaceToken(FString& Source, const TCHAR* Token, const FString& Replacement)
	{
		Source.ReplaceInline(Token, *Replacement, ESearchCase::CaseSensitive);
	}

    inline uint32 FFontRuntime::OriginalOptionalMask()
    {
        UScriptStruct* SlateFontInfoStruct = FSlateFontInfo::StaticStruct();
        UScriptStruct* FontOutlineSettingsStruct = FFontOutlineSettings::StaticStruct();
        if (!SlateFontInfoStruct || !FontOutlineSettingsStruct) return {};
		FProperty* LetterSpacingProperty = SlateFontInfoStruct->FindPropertyByName(TEXT("LetterSpacing"));
		FProperty* SkewAmountProperty = SlateFontInfoStruct->FindPropertyByName(TEXT("SkewAmount"));
		FProperty* ForceMonospacedProperty = SlateFontInfoStruct->FindPropertyByName(TEXT("bForceMonospaced"));
		FProperty* MonospacedWidthProperty = SlateFontInfoStruct->FindPropertyByName(TEXT("MonospacedWidth"));
		FProperty* MaterialIsStencilProperty = SlateFontInfoStruct->FindPropertyByName(TEXT("bMaterialIsStencil"));
		FProperty* MiteredCornersProperty = FontOutlineSettingsStruct->FindPropertyByName(TEXT("bMiteredCorners"));
		FProperty* SeparateFillAlphaProperty = FontOutlineSettingsStruct->FindPropertyByName(TEXT("bSeparateFillAlpha"));
		FProperty* ApplyOutlineToDropShadowsProperty = FontOutlineSettingsStruct->FindPropertyByName(TEXT("bApplyOutlineToDropShadows"));
        FProperty* Properties[] = {LetterSpacingProperty, SkewAmountProperty, ForceMonospacedProperty, MonospacedWidthProperty, MaterialIsStencilProperty, MiteredCornersProperty, SeparateFillAlphaProperty, ApplyOutlineToDropShadowsProperty};
        uint32 Mask = 0;
        for (int32 Index = 0; Index < UE_ARRAY_COUNT(Properties); ++Index) if (Properties[Index]) Mask |= 1u << Index;
        return Mask;
    }
    inline FString FFontRuntime::BuildOriginalFontBody()
    {
        UScriptStruct* SlateFontInfoStruct = FSlateFontInfo::StaticStruct();
        UScriptStruct* FontOutlineSettingsStruct = FFontOutlineSettings::StaticStruct();
        if (!SlateFontInfoStruct || !FontOutlineSettingsStruct) return {};
		FProperty* LetterSpacingProperty = SlateFontInfoStruct->FindPropertyByName(TEXT("LetterSpacing"));
		FProperty* SkewAmountProperty = SlateFontInfoStruct->FindPropertyByName(TEXT("SkewAmount"));
		FProperty* ForceMonospacedProperty = SlateFontInfoStruct->FindPropertyByName(TEXT("bForceMonospaced"));
		FProperty* MonospacedWidthProperty = SlateFontInfoStruct->FindPropertyByName(TEXT("MonospacedWidth"));
		FProperty* MaterialIsStencilProperty = SlateFontInfoStruct->FindPropertyByName(TEXT("bMaterialIsStencil"));
		FProperty* MiteredCornersProperty = FontOutlineSettingsStruct->FindPropertyByName(TEXT("bMiteredCorners"));
		FProperty* SeparateFillAlphaProperty = FontOutlineSettingsStruct->FindPropertyByName(TEXT("bSeparateFillAlpha"));
		FProperty* ApplyOutlineToDropShadowsProperty = FontOutlineSettingsStruct->FindPropertyByName(TEXT("bApplyOutlineToDropShadows"));
		FString ScriptBody = TEXT(R"AS(
			int SetFontFromStruct()
			{
				UTextBlock Text = Cast<UTextBlock>(MakeWidget(UTextBlock::StaticClass(), n"FontInfoProbe"));
				if (Text == nullptr)
				{
					return 0;
				}

				FSlateFontInfo Font;
				Font.Size = 31.0f;
				Font.TypefaceFontName = n"Bold";
				__SET_OPTIONAL_FONT_FIELDS__
				Font.OutlineSettings.OutlineSize = 2;
				Font.OutlineSettings.OutlineColor = FLinearColor(0.2f, 0.4f, 0.6f, 0.8f);
				__SET_OPTIONAL_OUTLINE_FIELDS__

				if (Font.FontObject != nullptr || Font.FontMaterial != nullptr)
				{
					return 5;
				}
				if (Font.Size != 31.0f)
				{
					return 10;
				}
				if (Font.TypefaceFontName != n"Bold")
				{
					return 20;
				}
				__CHECK_OPTIONAL_FONT_FIELDS__
				if (Font.OutlineSettings.OutlineSize != 2
					|| Font.OutlineSettings.OutlineMaterial != nullptr)
				{
					return 45;
				}
				__CHECK_OPTIONAL_OUTLINE_FIELDS__
				if (Font.OutlineSettings.OutlineColor.R != 0.2f
					|| Font.OutlineSettings.OutlineColor.G != 0.4f
					|| Font.OutlineSettings.OutlineColor.B != 0.6f
					|| Font.OutlineSettings.OutlineColor.A != 0.8f)
				{
					return 46;
				}

				Font.Size += 1.0f;
				__MUTATE_OPTIONAL_FONT_FIELDS__
				Font.OutlineSettings.OutlineSize += 1;
				FSlateFontInfo CopiedFont = Font;
				Text.SetFont(CopiedFont);
				return 1;
			}
			)AS");
        ReplaceToken(
			ScriptBody,
			TEXT("__SET_OPTIONAL_FONT_FIELDS__"),
			FString()
			+ (LetterSpacingProperty != nullptr ? TEXT("\n\t\t\t\tFont.LetterSpacing = 4;") : TEXT(""))
			+ (SkewAmountProperty != nullptr ? TEXT("\n\t\t\t\tFont.SkewAmount = 0.125f;") : TEXT(""))
			+ (ForceMonospacedProperty != nullptr ? TEXT("\n\t\t\t\tFont.bForceMonospaced = true;") : TEXT(""))
			+ (MaterialIsStencilProperty != nullptr ? TEXT("\n\t\t\t\tFont.bMaterialIsStencil = true;") : TEXT(""))
			+ (MonospacedWidthProperty != nullptr ? TEXT("\n\t\t\t\tFont.MonospacedWidth = 1.25f;") : TEXT("")));
        ReplaceToken(
			ScriptBody,
			TEXT("__SET_OPTIONAL_OUTLINE_FIELDS__"),
			FString()
			+ (MiteredCornersProperty != nullptr ? TEXT("\n\t\t\t\tFont.OutlineSettings.bMiteredCorners = true;") : TEXT(""))
			+ (SeparateFillAlphaProperty != nullptr ? TEXT("\n\t\t\t\tFont.OutlineSettings.bSeparateFillAlpha = true;") : TEXT(""))
			+ (ApplyOutlineToDropShadowsProperty != nullptr ? TEXT("\n\t\t\t\tFont.OutlineSettings.bApplyOutlineToDropShadows = true;") : TEXT("")));
        ReplaceToken(
			ScriptBody,
			TEXT("__CHECK_OPTIONAL_FONT_FIELDS__"),
			FString()
			+ (LetterSpacingProperty != nullptr ? TEXT("\n\t\t\t\tif (Font.LetterSpacing != 4)\n\t\t\t\t{\n\t\t\t\t\treturn 30;\n\t\t\t\t}") : TEXT(""))
			+ (SkewAmountProperty != nullptr ? TEXT("\n\t\t\t\tif (Font.SkewAmount != 0.125f)\n\t\t\t\t{\n\t\t\t\t\treturn 31;\n\t\t\t\t}") : TEXT(""))
			+ (ForceMonospacedProperty != nullptr ? TEXT("\n\t\t\t\tif (!Font.bForceMonospaced)\n\t\t\t\t{\n\t\t\t\t\treturn 35;\n\t\t\t\t}") : TEXT(""))
			+ (MaterialIsStencilProperty != nullptr ? TEXT("\n\t\t\t\tif (!Font.bMaterialIsStencil)\n\t\t\t\t{\n\t\t\t\t\treturn 36;\n\t\t\t\t}") : TEXT(""))
			+ (MonospacedWidthProperty != nullptr ? TEXT("\n\t\t\t\tif (Font.MonospacedWidth != 1.25f)\n\t\t\t\t{\n\t\t\t\t\treturn 37;\n\t\t\t\t}") : TEXT("")));
        ReplaceToken(
			ScriptBody,
			TEXT("__CHECK_OPTIONAL_OUTLINE_FIELDS__"),
			FString()
			+ (MiteredCornersProperty != nullptr ? TEXT("\n\t\t\t\tif (!Font.OutlineSettings.bMiteredCorners)\n\t\t\t\t{\n\t\t\t\t\treturn 47;\n\t\t\t\t}") : TEXT(""))
			+ (SeparateFillAlphaProperty != nullptr ? TEXT("\n\t\t\t\tif (!Font.OutlineSettings.bSeparateFillAlpha)\n\t\t\t\t{\n\t\t\t\t\treturn 48;\n\t\t\t\t}") : TEXT(""))
			+ (ApplyOutlineToDropShadowsProperty != nullptr ? TEXT("\n\t\t\t\tif (!Font.OutlineSettings.bApplyOutlineToDropShadows)\n\t\t\t\t{\n\t\t\t\t\treturn 49;\n\t\t\t\t}") : TEXT("")));
        ReplaceToken(
			ScriptBody,
			TEXT("__MUTATE_OPTIONAL_FONT_FIELDS__"),
			FString()
			+ (LetterSpacingProperty != nullptr ? TEXT("\n\t\t\t\tFont.LetterSpacing += 2;") : TEXT(""))
			+ (SkewAmountProperty != nullptr ? TEXT("\n\t\t\t\tFont.SkewAmount += 0.125f;") : TEXT(""))
			+ (MonospacedWidthProperty != nullptr ? TEXT("\n\t\t\t\tFont.MonospacedWidth += 0.25f;") : TEXT("")));
        return ScriptBody;
    }
}
