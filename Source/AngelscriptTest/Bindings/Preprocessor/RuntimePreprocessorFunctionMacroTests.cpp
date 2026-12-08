#include "RuntimePreprocessorTestUtils.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptFunctionMacroFile
{
using namespace AngelscriptPreprocessorTestUtils;

PreprocessorTestHelpers::FResult RunPreprocess(FAngelscriptEngine& Engine, const PreprocessorTestHelpers::FFixtureFile& File)
{
    PreprocessorTestHelpers::FResult Result;
    Engine.ResetDiagnostics();
    TArray<TPair<FString, FString>> FilePairs;
    FilePairs.Emplace(File.RelativePath, File.AbsolutePath);
    TArray<FAngelscriptEngine::FDiagnostic> LowerDiagnostics;
    Result.bSuccess = PreprocessorTestHelpers::RunSinglePassOnFiles(
        &Engine,
        FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext(),
        FilePairs,
        Result.Modules,
        &LowerDiagnostics);
    for (const auto& Pair : Engine.Diagnostics) Result.AllDiagnostics.Append(Pair.Value.Diagnostics);
    if (Result.AllDiagnostics.IsEmpty()) Result.AllDiagnostics.Append(LowerDiagnostics);
    for (const auto& D : Result.AllDiagnostics) if (D.bIsError) ++Result.ErrorCount;
    return Result;
}

struct FVerifyEditorModeRestored
{
    FAutomationTestBase& Test;
    FAngelscriptEngine& Engine;
    bool Previous;
    ~FVerifyEditorModeRestored()
    { if (Test.TestEqual(TEXT("Original Editor-script mode restored"), Engine.ShouldUseEditorScripts(), Previous)) Test.AddInfo(TEXT("FunctionMacroEditorMode Restored=1")); }
};

bool VerifyEditorRuntime(FRuntimeLiteralFixture& Fixture, const PreprocessorTestHelpers::FFixtureFile& File)
{
    FAutomationTestBase& Test = Fixture.Test;
    FString Source;
    if (!Test.TestTrue(TEXT("Original Editor conditional source is readable"), FFileHelper::LoadFileToString(Source, *File.AbsolutePath))) return false;
    FCompileObservation Observation;
    if (!Test.TestTrue(TEXT("Original Editor conditional source reaches Runtime Ready"), Fixture.Compile(FName(TEXT("Tests.Preprocessor.FunctionMacros.EditorConditionalMembers")), File.RelativePath, Source, Observation))) return false;
    UClass* Class = Fixture.CompiledOwner->FindScriptClass(TEXT("UEditorConditionalCarrier"));
    if (!Test.TestNotNull(TEXT("Original Editor class is published"), Class)) return false;
    FIntProperty* Property = FindFProperty<FIntProperty>(Class, TEXT("EditorValue"));
    UFunction* Function = Class->FindFunctionByName(TEXT("ReadEditorValue"));
    if (!Test.TestNotNull(TEXT("Original Editor property is published"), Property)
        || !Test.TestNotNull(TEXT("Original Editor function is published"), Function)) return false;
    bool Good = Test.TestTrue(TEXT("Published property has CPF_EditorOnly"), Property->HasAnyPropertyFlags(CPF_EditorOnly));
    Good &= Test.TestTrue(TEXT("Published function has FUNC_EditorOnly"), Function->HasAnyFunctionFlags(FUNC_EditorOnly));
    TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
    if (!Test.TestNotNull(TEXT("Original Editor class creates real object"), Object.Get())) return false;
    struct FParameters { int32 ReturnValue = 0; } Parameters;
    Object->ProcessEvent(Function, &Parameters);
    Good &= Test.TestEqual(TEXT("Original Editor method executes its body"), Parameters.ReturnValue, 7);
    if (Good) Test.AddInfo(TEXT("FunctionMacroRuntime PropertyEditorOnly=1 FunctionEditorOnly=1 ReadEditorValue=7"));
    return Good;
}

TEST_CLASS_WITH_FLAGS(FunctionMacros, "Angelscript.UnitTest.Runtime", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(RejectUnsupportedConditionalPlacement)
	{
		using namespace PreprocessorTestHelpers;


		FRuntimeLiteralFixture RuntimeOwner(*TestRunner);
        if (!RuntimeOwner.EnsurePreprocessOwner()) return;
        FAngelscriptEngine& Engine = *RuntimeOwner.PreprocessContext();
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		struct FConditionalCase
		{
			const TCHAR* Label;
			const TCHAR* RelativePath;
			const TCHAR* Source;
			int32 ExpectedRow;
		};

		const TArray<FConditionalCase> InvalidCases = {
			{
				TEXT("Function in unsupported conditional"),
				TEXT("Tests/Preprocessor/FunctionMacros/InvalidConditionalFunction.as"),
				TEXT(R"(
UCLASS()
class UBadFunctionConditionalCarrier : UObject
{
#ifndef UNKNOWN_FLAG
    UFUNCTION()
    int BadFunction()
    {
        return 1;
    }
#endif
}
)"),
				5
			},
			{
				TEXT("Property in unsupported conditional"),
				TEXT("Tests/Preprocessor/FunctionMacros/InvalidConditionalProperty.as"),
				TEXT(R"(
UCLASS()
class UBadPropertyConditionalCarrier : UObject
{
#ifndef UNKNOWN_FLAG
    UPROPERTY()
    int BadValue;
#endif
}
)"),
				5
			}
		};

		for (const FConditionalCase& Case : InvalidCases)
		{
			Engine.ResetDiagnostics();
			Engine.LastEmittedDiagnostics.Empty();

			FFixtureFile File(Case.RelativePath, Case.Source);
			auto Result = RunPreprocess(Engine, File);

			ASSERT_THAT(IsFalse(
				Result.bSuccess,
				FString::Printf(TEXT("%s should fail"), Case.Label)));
			AssertErrorCount(*TestRunner, Result, 1);
			AssertDiagnosticContains(*TestRunner, Result,
				TEXT("Cannot put a UPROPERTY or UFUNCTION inside preprocessor conditions"));
			AssertDiagnosticAt(*TestRunner, Result,
				TEXT("Cannot put a UPROPERTY or UFUNCTION"), Case.ExpectedRow, 5);
		}

		// Positive case: EDITOR conditional should succeed
		Engine.ResetDiagnostics();
		Engine.LastEmittedDiagnostics.Empty();
		const bool bOriginalUseEditorScripts = Engine.ShouldUseEditorScripts();
        FVerifyEditorModeRestored VerifyMode{*TestRunner, Engine, bOriginalUseEditorScripts};
		Engine.SetUseEditorScriptsForTesting(true);
		ON_SCOPE_EXIT { Engine.SetUseEditorScriptsForTesting(bOriginalUseEditorScripts); };

		FFixtureFile EditorFile(TEXT("Tests/Preprocessor/FunctionMacros/EditorConditionalMembers.as"), TEXT(R"(
UCLASS()
class UEditorConditionalCarrier : UObject
{
#if EDITOR
    UPROPERTY()
    int EditorValue;

    UFUNCTION()
    int ReadEditorValue()
    {
        return 7;
    }
#endif
}
)"));

		auto EditorResult = RunPreprocess(Engine, EditorFile);

		AssertPreprocessSucceeded(*TestRunner, EditorResult);

		FAngelscriptModuleDesc* EditorModule = EditorResult.FindModule(
			TEXT("Tests.Preprocessor.FunctionMacros.EditorConditionalMembers"));
		ASSERT_THAT(IsNotNull(EditorModule, TEXT("Should find editor module")));
        if (!EditorModule) return;

		const TSharedPtr<FAngelscriptClassDesc> ClassDesc = EditorModule->GetClass(TEXT("UEditorConditionalCarrier"));
		ASSERT_THAT(IsTrue(ClassDesc.IsValid(), TEXT("Should have class descriptor")));
        if (!ClassDesc.IsValid()) return;

		const TSharedPtr<FAngelscriptPropertyDesc> Prop = ClassDesc->GetProperty(TEXT("EditorValue"));
		const TSharedPtr<FAngelscriptFunctionDesc> Func = ClassDesc->GetMethod(TEXT("ReadEditorValue"));
		ASSERT_THAT(IsTrue(Prop.IsValid(), TEXT("Should have EditorValue property")));
		ASSERT_THAT(IsTrue(Func.IsValid(), TEXT("Should have ReadEditorValue method")));
        if (!Prop.IsValid() || !Func.IsValid()) return;
		ASSERT_THAT(IsTrue(
			Prop->Meta.Contains(FName(TEXT("EditorOnly"))),
			TEXT("Property should have EditorOnly meta")));
		ASSERT_THAT(IsTrue(
			Func->Meta.Contains(FName(TEXT("EditorOnly"))),
			TEXT("Function should have EditorOnly meta")));

        VerifyEditorRuntime(RuntimeOwner, EditorFile);
        TestRunner->AddInfo(TEXT("FunctionMacroConditional InvalidFunctionAndProperty=2 EditorMetadata=1"));
		}
	}

	TEST_METHOD(InvalidSpecifiersReportDiagnostics)
	{
		using namespace PreprocessorTestHelpers;


		FRuntimeLiteralFixture RuntimeOwner(*TestRunner);
        if (!RuntimeOwner.EnsurePreprocessOwner()) return;
        FAngelscriptEngine& Engine = *RuntimeOwner.PreprocessContext();
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		struct FSpecifierCase
		{
			const TCHAR* Label;
			const TCHAR* RelativePath;
			const TCHAR* Source;
			const TCHAR* ExpectedMessage;
			int32 ExpectedRow;
			int32 ExpectedColumn;
		};

		const TArray<FSpecifierCase> Cases = {
			{
				TEXT("Global BlueprintEvent"),
				TEXT("Tests/Preprocessor/FunctionMacros/InvalidSpecifierGlobalBlueprintEvent.as"),
				TEXT(R"(
UFUNCTION(BlueprintEvent)
int BadGlobalEvent()
{
    return 1;
}
)"),
				TEXT("Global UFUNCTION() BadGlobalEvent may not be marked BlueprintEvent."),
				1,
				1
			},
			{
				TEXT("Conflicting BlueprintEvent+Override"),
				TEXT("Tests/Preprocessor/FunctionMacros/InvalidSpecifierBlueprintConflict.as"),
				TEXT(R"(
UCLASS()
class UBadCarrier : UObject
{
    UFUNCTION(BlueprintEvent, BlueprintOverride)
    int Conflict()
    {
        return 1;
    }
}
)"),
				TEXT("UFUNCTION() Conflict cannot be both BlueprintEvent and BlueprintOverride."),
				4,
				5
			},
			{
				TEXT("Unknown function specifier"),
				TEXT("Tests/Preprocessor/FunctionMacros/InvalidSpecifierUnknown.as"),
				TEXT(R"(
UCLASS()
class UBadCarrier : UObject
{
    UFUNCTION(DefinitelyUnknownSpecifier)
    void Unknown()
    {
    }
}
)"),
				TEXT("Unknown function specifier DefinitelyUnknownSpecifier on method UBadCarrier::Unknown."),
				4,
				15
			}
		};

		for (const FSpecifierCase& Case : Cases)
		{
			Engine.ResetDiagnostics();
			Engine.LastEmittedDiagnostics.Empty();

			FFixtureFile File(Case.RelativePath, Case.Source);
			auto Result = RunPreprocess(Engine, File);

			ASSERT_THAT(IsFalse(
				Result.bSuccess,
				FString::Printf(TEXT("%s should fail"), Case.Label)));
			AssertErrorCount(*TestRunner, Result, 1);
			AssertDiagnosticContains(*TestRunner, Result, Case.ExpectedMessage);
			AssertDiagnosticAt(*TestRunner, Result, Case.ExpectedMessage, Case.ExpectedRow, Case.ExpectedColumn);
		}

        TestRunner->AddInfo(TEXT("FunctionMacroSpecifiers GlobalEvent=1 Conflict=1 Unknown=1 ExactDiagnostics=1"));
		}
	}

};
}
#endif
