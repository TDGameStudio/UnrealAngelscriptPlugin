#include "BindTestHarness.h"
#include "Core/AngelscriptEngine.h"
#include "RuntimePreprocessorTestUtils.h"
#include "ClassGenerator/ASClass.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "frontend/Unreal/AngelscriptSinglePassASTLowering.h"
#if WITH_ANGELSCRIPT_TESTS
namespace ComposeRejectionCoveragePrivate
{
	inline bool IsInlineASWhitespace(const TCHAR Character)
	{
		return Character == TEXT(' ') || Character == TEXT('\t') || Character == TEXT('\r');
	}

	inline bool IsInlineASWhitespaceOnlyLine(const FString& Line)
	{
		for (const TCHAR Character : Line)
		{
			if (!IsInlineASWhitespace(Character))
			{
				return false;
			}
		}

		return true;
	}

	inline int32 CountInlineASIndent(const FString& Line)
	{
		int32 Count = 0;
		for (const TCHAR Character : Line)
		{
			if (!IsInlineASWhitespace(Character))
			{
				break;
			}

			++Count;
		}

		return Count;
	}

	inline FString NormalizeInlineASSource(const TCHAR* Source)
	{
		if (Source == nullptr)
		{
			return FString();
		}

		FString Text(Source);
		Text.ReplaceInline(TEXT("\r\n"), TEXT("\n"));
		Text.ReplaceInline(TEXT("\r"), TEXT("\n"));

		TArray<FString> Lines;
		Text.ParseIntoArrayLines(Lines, false);
		while (Lines.Num() > 0 && IsInlineASWhitespaceOnlyLine(Lines[0]))
		{
			Lines.RemoveAt(0, 1, EAllowShrinking::No);
		}
		while (Lines.Num() > 0 && IsInlineASWhitespaceOnlyLine(Lines.Last()))
		{
			Lines.Pop(EAllowShrinking::No);
		}

		int32 CommonIndent = MAX_int32;
		for (const FString& Line : Lines)
		{
			if (!IsInlineASWhitespaceOnlyLine(Line))
			{
				CommonIndent = FMath::Min(CommonIndent, CountInlineASIndent(Line));
			}
		}
		if (CommonIndent == MAX_int32)
		{
			CommonIndent = 0;
		}

		FString Result;
		for (int32 LineIndex = 0; LineIndex < Lines.Num(); ++LineIndex)
		{
			FString Line = Lines[LineIndex];
			if (!IsInlineASWhitespaceOnlyLine(Line) && CommonIndent > 0)
			{
				Line.RightChopInline(CommonIndent, EAllowShrinking::No);
			}

			if (LineIndex > 0)
			{
				Result += TEXT("\n");
			}
			Result += Line;
		}

		return Result;
	}

    struct FCurrentComposeRejectionRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Runtime;
        explicit FCurrentComposeRejectionRuntime(FAutomationTestBase& Test):Runtime(Test){}
        FAngelscriptEngine* Start()
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Runtime.Compile(TEXT("ComposeRejectionSeed"),TEXT("ComposeRejectionSeed.as"),TEXT("int ComposeRejectionSeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
        }
    };

struct FScopedAutomaticImportsOverride
{
	explicit FScopedAutomaticImportsOverride(asIScriptEngine* InScriptEngine)
		: ScriptEngine(InScriptEngine)
		, PreviousValue(InScriptEngine != nullptr ? InScriptEngine->GetEngineProperty(asEP_AUTOMATIC_IMPORTS) : 0)
	{
		if (ScriptEngine != nullptr)
		{
			ScriptEngine->SetEngineProperty(asEP_AUTOMATIC_IMPORTS, 0);
		}
	}

	~FScopedAutomaticImportsOverride()
	{
		if (ScriptEngine != nullptr)
		{
			ScriptEngine->SetEngineProperty(asEP_AUTOMATIC_IMPORTS, PreviousValue);
		}
	}

	asIScriptEngine* ScriptEngine = nullptr;
	asPWORD PreviousValue = 0;
};
UClass* FindGeneratedClass(FAngelscriptEngine* Engine, FName ClassName)
{
	if (Engine == nullptr)
	{
		return nullptr;
	}

	UPackage* Package = Engine->GetPackageInstance();
	if (Package == nullptr)
	{
		return nullptr;
	}

	const FString ClassNameStr = ClassName.ToString();
	if (UClass* Found = FindObject<UClass>(Package, *ClassNameStr))
	{
		if (UASClass* ScriptClass = Cast<UASClass>(Found))
		{
			return ScriptClass->GetMostUpToDateClass();
		}
		return Found;
	}

	if (ClassNameStr.Len() >= 2 && (ClassNameStr[0] == TEXT('U') || ClassNameStr[0] == TEXT('A')) && FChar::IsUpper(ClassNameStr[1]))
	{
		if (UClass* Found = FindObject<UClass>(Package, *ClassNameStr.Mid(1)))
		{
			if (UASClass* ScriptClass = Cast<UASClass>(Found))
			{
				return ScriptClass->GetMostUpToDateClass();
			}
			return Found;
		}
	}

	return nullptr;
}
struct FBindFixture_RuntimeComposeRejectionCoverageTests_ComposeRejectionCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using ComposeRejectionCoverage = FBindFixture_RuntimeComposeRejectionCoverageTests_ComposeRejectionCoverage_0;

private:
	inline static const FName ModuleName = FName(TEXT("ComposeOntoMissingTargetMod"));
	inline static const FString RelativeFilename = FString(TEXT("ComposeOntoMissingTargetMod.as"));
	inline static const FName GeneratedClassName = FName(TEXT("UComposeOntoProbe"));
	inline static const FName ComposeHostClassName = FName(TEXT("UComposeOntoHost"));
	inline static const FName ComposeProjectedClassName = FName(TEXT("UComposeOntoProjected"));
	inline static const FString MissingComposeTarget = FString(TEXT("UNonexistentComposeHost"));
	inline static const TCHAR* const ExpectedHotReloadError =
		TEXT("An error was encountered during angelscript hot reload. Keeping old angelscript code active.");
	inline static const TCHAR* const ExpectedComposeUnsupportedFragment = TEXT("compose materialization is not implemented yet");

	struct FPreparedAnnotatedModules
	{
		FString AbsoluteFilename;
		TArray<TSharedRef<FAngelscriptModuleDesc>> Modules;
	};

	static FString BuildComposeOntoProbeScript()
	{
		return NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class UComposeOntoProbe : UObject
			{
				UFUNCTION()
				int GetValue()
				{
					return 7;
				}
			}
			)AS"));
	}

	static FString BuildComposeOntoValidTargetScript()
	{
		return NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class UComposeOntoHost : UObject
			{
				UFUNCTION()
				int GetHostValue()
				{
					return 11;
				}
			}

			UCLASS()
			class UComposeOntoProjected : UObject
			{
				UFUNCTION()
				int GetProjectedValue()
				{
					return 17;
				}
			}
			)AS"));
	}

	static bool PrepareAnnotatedModulesForGenerator(
		FAutomationTestBase& Test,
        FCurrentComposeRejectionRuntime& Fixture,
		FAngelscriptEngine& Engine,
		const FString& ScriptSource,
		FPreparedAnnotatedModules& OutPreparedModules)
	{
		const FString AutomationDirectory = Fixture.Runtime.Root / TEXT("PreparedCompose");
		const FString UniqueSuffix = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		OutPreparedModules.AbsoluteFilename = FPaths::Combine(
			AutomationDirectory,
			FString::Printf(TEXT("%s_%s.as"), *ModuleName.ToString(), *UniqueSuffix));

		IFileManager::Get().MakeDirectory(*AutomationDirectory, true);
		if (!FFileHelper::SaveStringToFile(ScriptSource, *OutPreparedModules.AbsoluteFilename))
		{
			Test.AddError(FString::Printf(
				TEXT("ComposeOntoClass missing-target test failed to write fixture script to '%s'."),
				*OutPreparedModules.AbsoluteFilename));
			return false;
		}

		const FAngelscriptSource Sources[] = {
			FAngelscriptSource::FromGameFile(RelativeFilename, OutPreparedModules.AbsoluteFilename),
		};
		const AngelscriptPreprocessorTestUtils::PreprocessorTestHelpers::FSession Lowered =
			AngelscriptPreprocessorTestUtils::PreprocessorTestHelpers::RunSinglePassLowering(
				Engine,
				Sources,
				FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext());
		if (!Lowered.Result.bSuccess)
		{
			Test.AddError(TEXT("ComposeOntoClass test failed to run single-pass AST lowering for the prepared annotated module."));
			return false;
		}
		OutPreparedModules.Modules = Lowered.Result.Modules;
		for (const TSharedRef<FAngelscriptModuleDesc>& Module : OutPreparedModules.Modules)
		{
			Module->bNeedsSinglePassLowering = true;
		}
		FNoDiscardAsserter LocalAssert(Test);
		if (!LocalAssert.AreEqual(
			1,
			OutPreparedModules.Modules.Num(),
			TEXT("ComposeOntoClass missing-target test should preprocess exactly one module descriptor")))
		{
			return false;
		}

		return true;
	}

	static bool DiagnosticsContainAllFragments(
		const FAngelscriptEngine& Engine,
		const FString& Section,
		const TArray<FString>& ExpectedFragments)
	{
		auto MatchesInList = [&](const TArray<FAngelscriptEngine::FDiagnostic>& List) -> bool
		{
			for (const FAngelscriptEngine::FDiagnostic& Diagnostic : List)
			{
				bool bMatchedAllFragments = Diagnostic.bIsError;
				for (const FString& Fragment : ExpectedFragments)
				{
					if (!Diagnostic.Message.Contains(Fragment))
					{
						bMatchedAllFragments = false;
						break;
					}
				}
				if (bMatchedAllFragments)
				{
					return true;
				}
			}
			return false;
		};

		if (const FAngelscriptEngine::FDiagnostics* FileDiagnostics = Engine.Diagnostics.Find(Section))
		{
			if (MatchesInList(FileDiagnostics->Diagnostics))
			{
				return true;
			}
		}
		for (const TPair<FString, FAngelscriptEngine::FDiagnostics>& Pair : Engine.Diagnostics)
		{
			if (MatchesInList(Pair.Value.Diagnostics))
			{
				return true;
			}
		}
		for (const TPair<FString, FAngelscriptEngine::FDiagnostics>& Pair : Engine.LastEmittedDiagnostics)
		{
			if (MatchesInList(Pair.Value.Diagnostics))
			{
				return true;
			}
		}
		return false;
	}

	static ECompileResult CompilePreparedAnnotatedModules(
		FAngelscriptEngine& Engine,
		const TArray<TSharedRef<FAngelscriptModuleDesc>>& ModulesToCompile)
	{
		TArray<TSharedRef<FAngelscriptModuleDesc>> CompiledModules;
		FScopedAutomaticImportsOverride AutomaticImportsOverride(Engine.GetScriptEngine());
		FAngelscriptEngineScope EngineScope(Engine);
		return Engine.CompileModules(ECompileType::FullReload, ModulesToCompile, CompiledModules);
	}
public:
	void MissingTargetFailsClosed()
	{
        // Current Runtime exposes this diagnostic through Engine.Diagnostics,checked below.
		TestRunner->AddExpectedErrorPlain(
			ComposeRejectionCoverage::ExpectedHotReloadError,
			EAutomationExpectedErrorFlags::Contains,
			1);

        FCurrentComposeRejectionRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Compose rejection fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);

		Engine.Diagnostics.Empty();
		Engine.LastEmittedDiagnostics.Empty();
		Engine.bDiagnosticsDirty = false;

		ComposeRejectionCoverage::FPreparedAnnotatedModules PreparedModules;
		if (!ComposeRejectionCoverage::PrepareAnnotatedModulesForGenerator(
			*TestRunner,
			Runtime,
			Engine,
			ComposeRejectionCoverage::BuildComposeOntoProbeScript(),
			PreparedModules))
		{
			return;
		}

		const FString PreparedModuleName = PreparedModules.Modules[0]->ModuleName;
		ON_SCOPE_EXIT
		{

			if (!PreparedModules.AbsoluteFilename.IsEmpty())
			{
				IFileManager::Get().Delete(*PreparedModules.AbsoluteFilename, false, true, true);
			}
		};

		if (!this->Assert.AreEqual(
			1,
			PreparedModules.Modules[0]->Classes.Num(),
			TEXT("ComposeOntoClass missing-target test should preprocess exactly one class descriptor")))
		{
			return;
		}

		TSharedPtr<FAngelscriptClassDesc> ClassDesc = PreparedModules.Modules[0]->Classes[0];
		if (!this->Assert.IsNotNull(ClassDesc.Get(), TEXT("ComposeOntoClass missing-target test should preprocess a class descriptor")))
		{
			return;
		}

		ClassDesc->ComposeOntoClass = ComposeRejectionCoverage::MissingComposeTarget;

		const ECompileResult CompileResult =
			ComposeRejectionCoverage::CompilePreparedAnnotatedModules(Engine, PreparedModules.Modules);
		const TArray<FString> ExpectedDiagnosticFragments
		{
			TEXT("ComposeOntoClass"),
			ComposeRejectionCoverage::MissingComposeTarget
		};

		ASSERT_THAT(AreEqual(
			ECompileResult::Error,
			CompileResult,
			TEXT("ComposeOntoClass missing-target test should fail compilation instead of silently succeeding")));
		ASSERT_THAT(IsTrue(
			ComposeRejectionCoverage::DiagnosticsContainAllFragments(
				Engine,
				PreparedModules.AbsoluteFilename,
				ExpectedDiagnosticFragments),
			TEXT("ComposeOntoClass missing-target test should emit a diagnostic naming the missing compose target")));
		ASSERT_THAT(IsNull(
			FindGeneratedClass(&Engine, ComposeRejectionCoverage::GeneratedClassName),
			TEXT("ComposeOntoClass missing-target test should not publish the composed script class")));
		ASSERT_THAT(IsTrue(
			!Engine.GetModuleByModuleName(PreparedModuleName).IsValid(),
			TEXT("ComposeOntoClass missing-target test should not publish a module record after failure")));
        TestRunner->AddInfo(TEXT("ComposeMissingTargetAllOriginalResultsCompleted"));

	}
	void ValidTargetDoesNotSilentlyPublishNoOpClass()
	{
        // Current Runtime exposes this diagnostic through Engine.Diagnostics,checked below.
		TestRunner->AddExpectedErrorPlain(
			ComposeRejectionCoverage::ExpectedHotReloadError,
			EAutomationExpectedErrorFlags::Contains,
			1);

        FCurrentComposeRejectionRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Compose rejection fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);

		Engine.Diagnostics.Empty();
		Engine.LastEmittedDiagnostics.Empty();
		Engine.bDiagnosticsDirty = false;

		ComposeRejectionCoverage::FPreparedAnnotatedModules PreparedModules;
		if (!ComposeRejectionCoverage::PrepareAnnotatedModulesForGenerator(
			*TestRunner,
			Runtime,
			Engine,
			ComposeRejectionCoverage::BuildComposeOntoValidTargetScript(),
			PreparedModules))
		{
			return;
		}

		const FString PreparedModuleName = PreparedModules.Modules[0]->ModuleName;
		ON_SCOPE_EXIT
		{

			if (!PreparedModules.AbsoluteFilename.IsEmpty())
			{
				IFileManager::Get().Delete(*PreparedModules.AbsoluteFilename, false, true, true);
			}
		};

		if (!this->Assert.AreEqual(
			2,
			PreparedModules.Modules[0]->Classes.Num(),
			TEXT("ComposeOntoClass valid-target test should preprocess exactly two class descriptors")))
		{
			return;
		}

		TSharedPtr<FAngelscriptClassDesc> HostClassDesc;
		TSharedPtr<FAngelscriptClassDesc> ProjectedClassDesc;
		for (const TSharedRef<FAngelscriptClassDesc>& ClassDesc : PreparedModules.Modules[0]->Classes)
		{
			if (ClassDesc->ClassName == ComposeRejectionCoverage::ComposeHostClassName.ToString())
			{
				HostClassDesc = ClassDesc;
			}
			else if (ClassDesc->ClassName == ComposeRejectionCoverage::ComposeProjectedClassName.ToString())
			{
				ProjectedClassDesc = ClassDesc;
			}
		}

		if (!this->Assert.IsNotNull(HostClassDesc.Get(), TEXT("ComposeOntoClass valid-target test should preprocess the compose host descriptor"))
			|| !this->Assert.IsNotNull(ProjectedClassDesc.Get(), TEXT("ComposeOntoClass valid-target test should preprocess the projected descriptor")))
		{
			return;
		}

		ProjectedClassDesc->ComposeOntoClass = ComposeRejectionCoverage::ComposeHostClassName.ToString();

		const ECompileResult CompileResult =
			ComposeRejectionCoverage::CompilePreparedAnnotatedModules(Engine, PreparedModules.Modules);
		const TArray<FString> ExpectedDiagnosticFragments
		{
			TEXT("ComposeOntoClass"),
			ComposeRejectionCoverage::ComposeHostClassName.ToString(),
			ComposeRejectionCoverage::ExpectedComposeUnsupportedFragment
		};

		ASSERT_THAT(AreEqual(
			ECompileResult::Error,
			CompileResult,
			TEXT("ComposeOntoClass valid-target test should fail compilation instead of silently publishing a no-op composed class")));
		ASSERT_THAT(IsTrue(
			ComposeRejectionCoverage::DiagnosticsContainAllFragments(
				Engine,
				PreparedModules.AbsoluteFilename,
				ExpectedDiagnosticFragments),
			TEXT("ComposeOntoClass valid-target test should emit an unsupported-yet diagnostic for the real compose target")));
		ASSERT_THAT(IsNull(
			FindGeneratedClass(&Engine, ComposeRejectionCoverage::ComposeProjectedClassName),
			TEXT("ComposeOntoClass valid-target test should not publish the projected compose class while compose materialization is unsupported")));
		ASSERT_THAT(IsTrue(
			!Engine.GetModuleByModuleName(PreparedModuleName).IsValid(),
			TEXT("ComposeOntoClass valid-target test should not publish a module record after the unsupported compose path")));
        TestRunner->AddInfo(TEXT("ComposeValidTargetAllOriginalResultsCompleted"));

	}
};

TEST_CASE("AngelscriptBind.Bindings.ComposeRejectionCoverage.MissingTargetFailsClosed", "[Bindings][ComposeRejectionCoverage]")
{
	FBindFixture_RuntimeComposeRejectionCoverageTests_ComposeRejectionCoverage_0 FixtureInstance;
	FixtureInstance.MissingTargetFailsClosed();
}
TEST_CASE("AngelscriptBind.Bindings.ComposeRejectionCoverage.ValidTargetDoesNotSilentlyPublishNoOpClass", "[Bindings][ComposeRejectionCoverage]")
{
	FBindFixture_RuntimeComposeRejectionCoverageTests_ComposeRejectionCoverage_0 FixtureInstance;
	FixtureInstance.ValidTargetDoesNotSilentlyPublishNoOpClass();
}

}
#endif
