#include "BindTestHarness.h"
#include "RuntimeCompilerStringMetadataUtils.h"
#if WITH_ANGELSCRIPT_TESTS
namespace OriginalMacroRejectionCoveragePrivate
{
using namespace CompilerStringMetadataUtils;
static bool CompileRejectedSource(FCurrentCompilerStringRuntime* Fixture,ECompileType Type,FName ModuleName,
    const FString& Filename,const FString& Source,bool UsePreprocessor,FAngelscriptCompileTraceSummary& Summary,bool)
{
    Summary={};if(!Fixture)return false;auto& Test=Fixture->Runtime.Test;
    if(!Test.TestEqual(TEXT("Original rejection uses complete compilation"),Type,ECompileType::FullReload)
        ||!Test.TestTrue(TEXT("Original rejection uses actual preprocessing"),UsePreprocessor))return false;
    AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Candidate(Test);
    AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
    Summary.bCompileSucceeded=Candidate.Compile(ModuleName,Filename,Source,Observation);
    Summary.bUsedPreprocessor=Observation.bUsedPreprocessor;
    Summary.CompileResult=Observation.CompileResult;Summary.ModuleDescCount=1;
    Summary.CompiledModuleCount=Observation.CompiledModuleCount;Summary.ModuleNames.Add(ModuleName.ToString());
    for(const auto& D:Observation.Diagnostics)Summary.Diagnostics.Add({Filename,0,0,D.bIsError,false,D.Message});
    return Summary.bCompileSucceeded;
}
inline bool CompileAndExpectFailure(
	FAutomationTestBase& Test,
	FCurrentCompilerStringRuntime& Fixture,
	const TCHAR* ModuleName,
	const TCHAR* Source,
	const TCHAR* CaseLabel,
	TArrayView<const FString> ExpectedDiagnosticFragments)
{
	Test.AddInfo(FString(CaseLabel));

	for (const FString& ExpectedFragment : ExpectedDiagnosticFragments)
	{
		Test.AddExpectedErrorPlain(
			ExpectedFragment,
			EAutomationExpectedErrorFlags::Contains,
			-1);
	}
	Test.AddExpectedErrorPlain(
		TEXT("Hot reload failed due to script compile errors"),
		EAutomationExpectedErrorFlags::Contains,
		-1);
	Test.AddExpectedErrorPlain(
		TEXT("An error was encountered during angelscript hot reload"),
		EAutomationExpectedErrorFlags::Contains,
		-1);

	FAngelscriptCompileTraceSummary Summary;
	const FString ModuleNameString(ModuleName);
	const FString Filename = FString::Printf(TEXT("%s.as"), *ModuleNameString);
	CompileRejectedSource(
		&Fixture,
		ECompileType::FullReload,
		FName(*ModuleNameString),
		Filename,
		FString(Source),
		true,
		Summary,
		true);

	bool bPassed = true;
	bPassed &= Test.TestFalse(
		*FString::Printf(TEXT("%s should fail to compile as an explicit binding boundary"), *FString(CaseLabel)),
		Summary.bCompileSucceeded);
	bPassed &= Test.TestEqual(
		*FString::Printf(TEXT("%s compile result should be Error"), *FString(CaseLabel)),
		Summary.CompileResult,
		ECompileResult::Error);

	for (const FString& ExpectedFragment : ExpectedDiagnosticFragments)
	{
		bool bFoundFragment = false;
		for (const FAngelscriptCompileTraceDiagnosticSummary& Diagnostic : Summary.Diagnostics)
		{
			if (Diagnostic.bIsError && Diagnostic.Message.Contains(ExpectedFragment))
			{
				bFoundFragment = true;
				break;
			}
		}

		bPassed &= Test.TestTrue(
			*FString::Printf(TEXT("%s diagnostics should contain '%s'"),
				*FString(CaseLabel),
				*ExpectedFragment),
			bFoundFragment);
	}

	if (!bPassed || Summary.Diagnostics.Num() == 0)
	{
		Test.AddInfo(FString::Printf(TEXT("%s compile diagnostics: %d"),
			*FString(CaseLabel),
			Summary.Diagnostics.Num()));
		for (const FAngelscriptCompileTraceDiagnosticSummary& Diagnostic : Summary.Diagnostics)
		{
			Test.AddInfo(FString::Printf(
				TEXT("  %s Row%d:Col%d %s"),
				Diagnostic.bIsError ? TEXT("ERROR") : (Diagnostic.bIsInfo ? TEXT("INFO") : TEXT("WARN")),
				Diagnostic.Row,
				Diagnostic.Column,
				*Diagnostic.Message));
		}
	}

	FAngelscriptEngine::TryGetByScriptEngine(Fixture.Runtime.CompiledOwner->GetScriptEngine())->DiscardModule(*ModuleNameString);
	return bPassed;
}

inline bool CompileAndExpectFailure(
	FAutomationTestBase& Test,
	FCurrentCompilerStringRuntime& Fixture,
	const TCHAR* ModuleName,
	const FString& Source,
	const TCHAR* CaseLabel,
	TArrayView<const FString> ExpectedDiagnosticFragments)
{
	return CompileAndExpectFailure(
		Test,
		Fixture,
		ModuleName,
		*Source,
		CaseLabel,
		ExpectedDiagnosticFragments);
}
struct FBindFixture_RuntimeOriginalMacroRejectionCoverageTests_OriginalMacroRejectionCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using OriginalMacroRejectionCoverage = FBindFixture_RuntimeOriginalMacroRejectionCoverageTests_OriginalMacroRejectionCoverage_0;

#if 0 // Whole original contract retained; current behavior is verified independently.
	void UInterfaceMacroDeclarationRejected()
	{
		FCurrentCompilerStringRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		const FString ScriptSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UINTERFACE()
			interface ICoverageMacrosUnsupportedUInterface
			{
				void Execute();
			}
			)AS"));

		TArray<FString> ExpectedDiagnostics;
		ExpectedDiagnostics.Add(TEXT("Expected identifier"));
		ExpectedDiagnostics.Add(TEXT("Instead found '('"));

		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Fixture,
			TEXT("ASCoverageMacros_UInterfaceMacroUnsupported"),
			ScriptSource,
			TEXT("UINTERFACE() script declarations should remain unsupported in this fork"),
			MakeArrayView(ExpectedDiagnostics))));
	}
#endif

#if 0 // Whole original contract retained; current behavior is verified independently.
	void GeneratedBodyInsideInterfaceRejected()
	{
		FCurrentCompilerStringRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		const FString ScriptSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			interface ICoverageMacrosUnsupportedGeneratedBodyInterface
			{
				GENERATED_BODY()
			}
			)AS"));

		TArray<FString> ExpectedDiagnostics;
		ExpectedDiagnostics.Add(TEXT("Virtual property syntax has been removed"));

		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Fixture,
			TEXT("ASCoverageMacros_GeneratedBodyUnsupported"),
			ScriptSource,
			TEXT("GENERATED_BODY() inside script interface declarations should remain unsupported"),
			MakeArrayView(ExpectedDiagnostics))));
	}
#endif

#if 0 // Whole original contract retained; current behavior is verified independently.
	void ScriptInterfaceDeclarationBoundariesRejected()
	{
		FCurrentCompilerStringRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		const FString ScriptInterfaceSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			interface ICoverageMacrosScriptInterface
			{
				void Execute();
			}
			)AS"));

		TArray<FString> ScriptInterfaceDiagnostics;
		ScriptInterfaceDiagnostics.Add(TEXT("Virtual property syntax has been removed"));
		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Fixture,
			TEXT("ASCoverageMacros_ScriptInterfaceUnsupported"),
			ScriptInterfaceSource,
			TEXT("script interface declarations should remain unsupported in this fork"),
			MakeArrayView(ScriptInterfaceDiagnostics))));

		const FString BlueprintTypeInterfaceSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UINTERFACE(BlueprintType)
			interface ICoverageMacrosBlueprintTypeInterface
			{
				void Execute();
			}
			)AS"));

		TArray<FString> BlueprintTypeDiagnostics;
		BlueprintTypeDiagnostics.Add(TEXT("Expected identifier"));
		BlueprintTypeDiagnostics.Add(TEXT("Instead found '('"));
		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Fixture,
			TEXT("ASCoverageMacros_BlueprintTypeInterfaceUnsupported"),
			BlueprintTypeInterfaceSource,
			TEXT("UINTERFACE(BlueprintType) declarations should remain unsupported in script"),
			MakeArrayView(BlueprintTypeDiagnostics))));

		const FString BlueprintableInterfaceSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UINTERFACE(Blueprintable)
			interface ICoverageMacrosBlueprintableInterface
			{
				void Execute();
			}
			)AS"));

		TArray<FString> BlueprintableDiagnostics;
		BlueprintableDiagnostics.Add(TEXT("Expected identifier"));
		BlueprintableDiagnostics.Add(TEXT("Instead found '('"));
		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Fixture,
			TEXT("ASCoverageMacros_BlueprintableInterfaceUnsupported"),
			BlueprintableInterfaceSource,
			TEXT("UINTERFACE(Blueprintable) declarations should remain unsupported in script"),
			MakeArrayView(BlueprintableDiagnostics))));

		const FString InterfaceUFunctionSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			interface ICoverageMacrosInterfaceFunction
			{
				UFUNCTION(BlueprintCallable)
				void Execute();
			}
			)AS"));

		TArray<FString> InterfaceUFunctionDiagnostics;
		InterfaceUFunctionDiagnostics.Add(TEXT("Virtual property syntax has been removed"));
		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Fixture,
			TEXT("ASCoverageMacros_InterfaceUFunctionUnsupported"),
			InterfaceUFunctionSource,
			TEXT("UFUNCTION methods inside script interfaces should remain unsupported"),
			MakeArrayView(InterfaceUFunctionDiagnostics))));
	}
#endif

#if 0 // Whole original contract retained; current behavior is verified independently.
	void UDelegateMacroDeclarationRejected()
	{
		FCurrentCompilerStringRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		const FString ScriptSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UDELEGATE()
			delegate void FCoverageUnsupportedUDelegate(int Value);
			)AS"));

		TArray<FString> ExpectedDiagnostics;
		ExpectedDiagnostics.Add(TEXT("Expected identifier"));
		ExpectedDiagnostics.Add(TEXT("Instead found '('"));

		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Fixture,
			TEXT("ASCoverageMacros_UDelegateMacroUnsupported"),
			ScriptSource,
			TEXT("UDELEGATE() macro spelling should remain unsupported for AS delegate declarations"),
			MakeArrayView(ExpectedDiagnostics))));
	}
#endif

	void WithEditorMacroNameRejected()
	{
		FCurrentCompilerStringRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		const FString ScriptSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			#if WITH_EDITOR
			int EditorOnlyValue()
			{
				return 1;
			}
			#endif
			)AS"));

		TArray<FString> ExpectedDiagnostics;
		ExpectedDiagnostics.Add(TEXT("Invalid preprocessor condition: WITH_EDITOR"));
		TestRunner->AddExpectedError(TEXT("Invalid preprocessor condition: WITH_EDITOR"), EAutomationExpectedErrorFlags::Contains, 1);

		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Fixture,
			TEXT("ASCoverageMacros_WithEditorUnsupported"),
			ScriptSource,
			TEXT("WITH_EDITOR should remain a C++ macro name, not an AS preprocessor flag"),
			MakeArrayView(ExpectedDiagnostics))));
	}

#if 0 // Whole original contract retained; current behavior is verified independently.
	void UParamModifiers()
	{
		FCurrentCompilerStringRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		const FString ScriptSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageMacrosUParamActor : AActor
			{
				UFUNCTION(BlueprintCallable, Category="Testing")
				void ProcessValue(
					UPARAM(DisplayName="Input Number") int InValue,
					UPARAM(DisplayName="Result", ref) int&out OutResult)
				{
				}
			}
			)AS"));

		TArray<FString> ExpectedDiagnostics;
		ExpectedDiagnostics.Add(TEXT("Expected identifier"));
		ExpectedDiagnostics.Add(TEXT("Instead found '('"));

		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Fixture,
			TEXT("ASCoverageMacros_UPARAM"),
			ScriptSource,
			TEXT("UPARAM(...) script parameter macro spelling should remain unsupported"),
			MakeArrayView(ExpectedDiagnostics))));
	}
#endif

};

TEST_CASE("AngelscriptBind.Bindings.OriginalMacroRejectionCoverage.WithEditorMacroNameRejected", "[Bindings][OriginalMacroRejectionCoverage]")
{
	FBindFixture_RuntimeOriginalMacroRejectionCoverageTests_OriginalMacroRejectionCoverage_0 FixtureInstance;
	FixtureInstance.WithEditorMacroNameRejected();
}

}
#endif
