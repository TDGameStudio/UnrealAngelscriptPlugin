#include "RuntimePreprocessorTestUtils.h"
#include "AngelscriptSettings.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptPreprocessorImportFile
{
using namespace AngelscriptPreprocessorTestUtils;

struct FScopedAutomaticImportsOverride
{
    asIScriptEngine* SDK;
    asPWORD Previous;
    explicit FScopedAutomaticImportsOverride(asIScriptEngine* Engine)
        : SDK(Engine), Previous(Engine ? Engine->GetEngineProperty(asEP_AUTOMATIC_IMPORTS) : 0)
    { if (SDK) SDK->SetEngineProperty(asEP_AUTOMATIC_IMPORTS, 0); }
    ~FScopedAutomaticImportsOverride() { if (SDK) SDK->SetEngineProperty(asEP_AUTOMATIC_IMPORTS, Previous); }
};

asIScriptFunction* GetFunctionByDecl(FAutomationTestBase& Test, asIScriptModule& Module, const TCHAR* Declaration)
{
    if (!Test.TestEqual(TEXT("Original import execution requests int Entry()"), FString(Declaration), FString(TEXT("int Entry()")))) return nullptr;
    asIScriptFunction* Result = nullptr;
    for (asUINT Index = 0; Index < Module.GetFunctionCount(); ++Index)
    {
        auto* Candidate = Module.GetFunctionByIndex(Index);
        if (!Candidate || FCStringAnsi::Strcmp(Candidate->GetName(), "Entry") || Candidate->GetParamCount() != 0
            || Candidate->GetReturnTypeId() != asTYPEID_INT32 || Candidate->GetObjectType()) continue;
        const char* Namespace = Candidate->GetNamespace(); if (Namespace && *Namespace) continue;
        if (Result) { Test.AddError(TEXT("Ambiguous original import Entry")); return nullptr; }
        Result = Candidate;
    }
    Test.TestNotNull(TEXT("Original imported Entry exists in actual compiled module"), Result);
    return Result;
}

bool ExecuteIntFunction(FAutomationTestBase& Test, FRuntimeLiteralFixture& Fixture, asIScriptFunction& Function, int32& Out)
{
    asIScriptEngine* SDK = Fixture.CompiledOwner ? Fixture.CompiledOwner->GetScriptEngine() : nullptr;
    auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(SDK);
    if (!Test.TestNotNull(TEXT("Imported function has a live Runtime owner"), Owner)) return false;
    FAngelscriptEngineScope Scope(*Owner);
    asIScriptContext* Context = SDK->CreateContext();
    if (!Test.TestNotNull(TEXT("Imported function has an execution context"), Context)) return false;
    ON_SCOPE_EXIT { Context->Release(); };
    if (!Test.TestTrue(TEXT("Original import function prepares"), Context->Prepare(&Function) >= 0)
        || !Test.TestEqual(TEXT("Original import function executes"), Context->Execute(), int32(asEXECUTION_FINISHED))) return false;
    Out = int32(Context->GetReturnDWord());
    Test.AddInfo(FString::Printf(TEXT("ImportRuntime Entry=%d Modules=%d"), Out, Fixture.CompiledOwner->GetPublishedModuleCount()));
    return true;
}

struct FBindFixture_RuntimePreprocessorImportTests_PreprocessorImports_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void CircularDependencyReportsChain()
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture Engine(*TestRunner);
        if (!Engine.EnsurePreprocessOwner()) return;
		{


		FFixtureFile FileA(TEXT("Tests/Preprocessor/ImportCycles/CircularA.as"), TEXT(R"(
import Tests.Preprocessor.ImportCycles.CircularB;
int FromA()
{
    return FromB();
}
)"));

		FFixtureFile FileB(TEXT("Tests/Preprocessor/ImportCycles/CircularB.as"), TEXT(R"(
import Tests.Preprocessor.ImportCycles.CircularA;
int FromB()
{
    return FromA();
}
)"));

		TArray<FFixtureFile> Files;
		Files.Emplace(MoveTemp(FileA));
		Files.Emplace(MoveTemp(FileB));

		auto Result = RunPreprocess(Engine, Files);
		LogProcessedCode(Result, TEXT("CircularDependency"));

		AssertPreprocessFailed(*TestRunner, Result);
		AssertDiagnosticContains(*TestRunner, Result, TEXT("Detected circular import"));
		AssertDiagnosticContains(*TestRunner, Result, TEXT("Tests.Preprocessor.ImportCycles.CircularA"));
		AssertDiagnosticContains(*TestRunner, Result, TEXT("Tests.Preprocessor.ImportCycles.CircularB"));
		ASSERT_THAT(IsTrue(
			Result.ErrorCount >= 3,
			TEXT("Circular import should emit at least 3 error diagnostics (headline + chain)")));
		ASSERT_THAT(AreEqual(
			0,
			Engine.GetActiveModules().Num(),
			TEXT("Circular import should not register active modules")));

		}
	}

	void AutomaticModeManualImportCompatibility()
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture Engine(*TestRunner);
        if (!Engine.EnsurePreprocessOwner()) return;
		{

		ASSERT_THAT(IsTrue(
			Engine.ShouldUseAutomaticImportMethod(),
			TEXT("Should run with automatic imports enabled")));

		FFixtureFile SharedFile(TEXT("Tests/Preprocessor/AutomaticImportCompat/Shared.as"), TEXT(R"(
int SharedValue()
{
    return 11;
}
)"));

		FFixtureFile ImportingFile(TEXT("Tests/Preprocessor/AutomaticImportCompat/UsesManualImport.as"), TEXT(R"(
import Tests.Preprocessor.AutomaticImportCompat.Shared;
int UseShared()
{
    return SharedValue();
}
)"));

		TArray<FFixtureFile> Files;
		Files.Emplace(MoveTemp(SharedFile));
		Files.Emplace(MoveTemp(ImportingFile));

		// Do NOT disable automatic imports for this test
		auto Result = RunPreprocess(Engine, Files, {}, /*bDisableAutomaticImports=*/ false);
		LogProcessedCode(Result, TEXT("AutomaticModeManualImport"));

		AssertPreprocessSucceeded(*TestRunner, Result);
		AssertModuleCount(*TestRunner, Result, 2);

		const FAngelscriptModuleDesc* SharedModule = AssertModuleExists(
			*TestRunner, Result, TEXT("Tests.Preprocessor.AutomaticImportCompat.Shared"));
		const FAngelscriptModuleDesc* ImportingModule = AssertModuleExists(
			*TestRunner, Result, TEXT("Tests.Preprocessor.AutomaticImportCompat.UsesManualImport"));

		if (SharedModule != nullptr)
		{
			AssertImportCount(*TestRunner, *SharedModule, 0);
		}

		if (ImportingModule != nullptr)
		{
			AssertImportCount(*TestRunner, *ImportingModule, 1);
			AssertModuleImports(*TestRunner, *ImportingModule,
				TEXT("Tests.Preprocessor.AutomaticImportCompat.Shared"));
			AssertModuleCodeNotContains(*TestRunner, Result, *ImportingModule,
				TEXT("import Tests.Preprocessor.AutomaticImportCompat.Shared;"));
		}

		// Check warning behavior based on settings
		const bool bWarningsEnabled = GetDefault<UAngelscriptSettings>()->bWarnOnManualImportStatements;
		const int32 ExpectedWarningCount = bWarningsEnabled ? 1 : 0;
		const int32 NonErrorCount = Result.AllDiagnostics.Num() - Result.ErrorCount;

		ASSERT_THAT(AreEqual(0, Result.ErrorCount, TEXT("Should emit no errors")));
		ASSERT_THAT(AreEqual(
			ExpectedWarningCount,
			NonErrorCount,
			TEXT("Warning count should match warning policy")));

		if (bWarningsEnabled && Result.AllDiagnostics.Num() > 0)
		{
			AssertDiagnosticContains(*TestRunner, Result,
				TEXT("Automatic imports are active, import statements will be ignored."));
		}

		}
	}

	void MissingSemicolonReportsSyntax()
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture Engine(*TestRunner);
        if (!Engine.EnsurePreprocessOwner()) return;
		{


		FFixtureFile SharedFile(TEXT("Tests/Preprocessor/MissingSemicolon/Shared.as"), TEXT(R"(
int SharedValue()
{
    return 11;
}
)"));

		FFixtureFile BrokenFile(TEXT("Tests/Preprocessor/MissingSemicolon/BrokenImport.as"), TEXT(R"(
import Tests.Preprocessor.MissingSemicolon.Shared
int UseShared()
{
    return SharedValue();
}
)"));

		TArray<FFixtureFile> Files;
		Files.Emplace(MoveTemp(SharedFile));
		Files.Emplace(MoveTemp(BrokenFile));

		auto Result = RunPreprocess(Engine, Files);
		LogProcessedCode(Result, TEXT("MissingSemicolon"));

		AssertPreprocessFailed(*TestRunner, Result);
		AssertErrorCount(*TestRunner, Result, 1);
		AssertDiagnosticContains(*TestRunner, Result, TEXT("Import statement is missing terminating ';'."));
		AssertDiagnosticAt(*TestRunner, Result, TEXT("Import statement is missing terminating"), 1);

		const FAngelscriptModuleDesc* BrokenModule = Result.FindModule(
			TEXT("Tests.Preprocessor.MissingSemicolon.BrokenImport"));
		if (this->Assert.IsNotNull(BrokenModule, TEXT("Broken module should still exist for diagnostics")))
		{
			ASSERT_THAT(AreEqual(
				0,
				BrokenModule->ImportedModules.Num(),
				TEXT("Broken module should not record malformed imports")));
		}

		}
	}

	void TrailingBlockCommentDoesNotPolluteModuleName()
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture Engine(*TestRunner);
        if (!Engine.EnsurePreprocessOwner()) return;
		{

		FFixtureFile SharedFile(TEXT("Tests/Preprocessor/ImportTrailingBlockComment/Shared.as"), TEXT(R"(
int SharedValue()
{
    return 11;
}
)"));

		FFixtureFile ImportingFile(TEXT("Tests/Preprocessor/ImportTrailingBlockComment/UsesShared.as"), TEXT(R"(
import Tests.Preprocessor.ImportTrailingBlockComment.Shared /* shared helpers */;
int Entry()
{
    return SharedValue();
}
)"));

		TArray<FFixtureFile> Files;
		Files.Emplace(MoveTemp(SharedFile));
		Files.Emplace(MoveTemp(ImportingFile));

		auto Result = RunPreprocess(Engine, Files);
		LogProcessedCode(Result, TEXT("TrailingBlockComment"));

		AssertPreprocessSucceeded(*TestRunner, Result);
		AssertErrorCount(*TestRunner, Result, 0);
		AssertNoDiagnostics(*TestRunner, Result);
		AssertModuleCount(*TestRunner, Result, 2);

		const FAngelscriptModuleDesc* ImportingModule = AssertModuleExists(
			*TestRunner, Result, TEXT("Tests.Preprocessor.ImportTrailingBlockComment.UsesShared"));
		if (ImportingModule != nullptr)
		{
			AssertImportCount(*TestRunner, *ImportingModule, 1);
			AssertModuleImports(*TestRunner, *ImportingModule,
				TEXT("Tests.Preprocessor.ImportTrailingBlockComment.Shared"));
			// Verify comment is NOT in the import name
			ASSERT_THAT(IsFalse(
				ImportingModule->ImportedModules.Contains(
					TEXT("Tests.Preprocessor.ImportTrailingBlockComment.Shared /* shared helpers */")),
				TEXT("Should not include block comment in module name")));
			AssertModuleCodeNotContains(*TestRunner, Result, *ImportingModule,
				TEXT("import Tests.Preprocessor.ImportTrailingBlockComment.Shared /* shared helpers */;"));
		}

		// Compile and verify execution
		Engine.ResetDiagnostics();
		TGuardValue<bool> AutomaticImportGuard(Engine.bUseAutomaticImportMethod, false);
		FScopedAutomaticImportsOverride AutomaticImportsOverride(Engine.GetScriptEngine());

		TArray<TSharedRef<FAngelscriptModuleDesc>> CompiledModules;
		const ECompileResult CompileResult = Engine.CompileModules(
			ECompileType::SoftReloadOnly, Result.Modules, CompiledModules);

		ASSERT_THAT(AreEqual(ECompileResult::FullyHandled, CompileResult, TEXT("Should compile as FullyHandled")));
		ASSERT_THAT(AreEqual(2, CompiledModules.Num(), TEXT("Should compile two modules")));

		if (CompileResult == ECompileResult::FullyHandled)
		{
			TSharedPtr<FAngelscriptModuleDesc> CompiledConsumer =
				Engine.GetModule(TEXT("Tests.Preprocessor.ImportTrailingBlockComment.UsesShared"));
			if (this->Assert.IsTrue(CompiledConsumer.IsValid(), TEXT("Consumer should be registered"))
				&& this->Assert.IsNotNull(CompiledConsumer->ScriptModule, TEXT("Should have script module")))
			{
				asIScriptFunction* EntryFunction = GetFunctionByDecl(
					*TestRunner, *CompiledConsumer->ScriptModule, TEXT("int Entry()"));
				if (EntryFunction != nullptr)
				{
					int32 EntryResult = 0;
					if (ExecuteIntFunction(*TestRunner, Engine, *EntryFunction, EntryResult))
					{
						ASSERT_THAT(AreEqual(11, EntryResult, TEXT("Should execute imported function → 11")));
					}
				}
			}
		}

		}
	}

	void DuplicateStatementsDeduplicateDependency()
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture Engine(*TestRunner);
        if (!Engine.EnsurePreprocessOwner()) return;
		{

		FFixtureFile SharedFile(TEXT("Tests/Preprocessor/ImportDedup/Shared.as"), TEXT(R"(
int SharedValue()
{
    return 17;
}
)"));

		FFixtureFile ConsumerFile(TEXT("Tests/Preprocessor/ImportDedup/Consumer.as"), TEXT(R"(
import Tests.Preprocessor.ImportDedup.Shared;
import Tests.Preprocessor.ImportDedup.Shared;
int Entry()
{
    return SharedValue();
}
)"));

		TArray<FFixtureFile> Files;
		Files.Emplace(MoveTemp(ConsumerFile));
		Files.Emplace(MoveTemp(SharedFile));

		auto Result = RunPreprocess(Engine, Files);
		LogProcessedCode(Result, TEXT("DuplicateDedup"));

		AssertPreprocessSucceeded(*TestRunner, Result);
		AssertModuleCount(*TestRunner, Result, 2);
		AssertErrorCount(*TestRunner, Result, 0);
		AssertNoDiagnostics(*TestRunner, Result);

		// Verify topological order: Shared before Consumer
		ASSERT_THAT(AreEqual(
			FString(TEXT("Tests.Preprocessor.ImportDedup.Shared -> Tests.Preprocessor.ImportDedup.Consumer")),
			Result.ModuleOrder(),
			TEXT("Module order should be provider-first")));

		const FAngelscriptModuleDesc* SharedModule = AssertModuleExists(
			*TestRunner, Result, TEXT("Tests.Preprocessor.ImportDedup.Shared"));
		const FAngelscriptModuleDesc* ConsumerModule = AssertModuleExists(
			*TestRunner, Result, TEXT("Tests.Preprocessor.ImportDedup.Consumer"));

		if (SharedModule != nullptr)
		{
			AssertImportCount(*TestRunner, *SharedModule, 0);
		}

		if (ConsumerModule != nullptr)
		{
			AssertImportCount(*TestRunner, *ConsumerModule, 1);
			AssertModuleImports(*TestRunner, *ConsumerModule, TEXT("Tests.Preprocessor.ImportDedup.Shared"));
			AssertModuleCodeNotContains(*TestRunner, Result, *ConsumerModule,
				TEXT("import Tests.Preprocessor.ImportDedup.Shared;"));
		}

		// Compile and execute
		if (Result.bSuccess)
		{
			TGuardValue<bool> AutomaticImportGuard(Engine.bUseAutomaticImportMethod, false);
			FScopedAutomaticImportsOverride AutomaticImportsOverride(Engine.GetScriptEngine());

			TArray<TSharedRef<FAngelscriptModuleDesc>> CompiledModules;
			const ECompileResult CompileResult = Engine.CompileModules(
				ECompileType::SoftReloadOnly, Result.Modules, CompiledModules);

			ASSERT_THAT(IsTrue(
				CompileResult == ECompileResult::FullyHandled || CompileResult == ECompileResult::PartiallyHandled,
				TEXT("Deduplicated imports should compile")));
			ASSERT_THAT(AreEqual(2, CompiledModules.Num(), TEXT("Should compile two modules")));
            ConsumerModule = Engine.GetModule(TEXT("Tests.Preprocessor.ImportDedup.Consumer")).Get();
            if (!TestRunner->TestTrue(TEXT("Dedup consumer uses its actual published descriptor"), ConsumerModule && ConsumerModule->ScriptModule)) return;

			if (ConsumerModule != nullptr && ConsumerModule->ScriptModule != nullptr)
			{
				asIScriptFunction* EntryFunction = GetFunctionByDecl(
					*TestRunner, *ConsumerModule->ScriptModule, TEXT("int Entry()"));
				if (EntryFunction != nullptr)
				{
					int32 EntryResult = 0;
					if (ExecuteIntFunction(*TestRunner, Engine, *EntryFunction, EntryResult))
					{
						ASSERT_THAT(AreEqual(17, EntryResult, TEXT("Should execute through deduplicated import → 17")));
					}
				}
			}
		}

		}
	}

	void TopologicalOrderRespectsDependencyChain()
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture Engine(*TestRunner);
        if (!Engine.EnsurePreprocessOwner()) return;
		{

		FFixtureFile BaseFile(TEXT("Tests/Preprocessor/ImportTopology/Base.as"), TEXT(R"(
int BaseValue()
{
    return 2;
}
)"));

		FFixtureFile SharedFile(TEXT("Tests/Preprocessor/ImportTopology/Shared.as"), TEXT(R"(
import Tests.Preprocessor.ImportTopology.Base;
int SharedValue()
{
    return BaseValue() + 3;
}
)"));

		FFixtureFile ConsumerFile(TEXT("Tests/Preprocessor/ImportTopology/Consumer.as"), TEXT(R"(
import Tests.Preprocessor.ImportTopology.Shared;
int Entry()
{
    return SharedValue() + 5;
}
)"));

		// Add in reverse order to test topological sort
		TArray<FFixtureFile> Files;
		Files.Emplace(MoveTemp(ConsumerFile));
		Files.Emplace(MoveTemp(SharedFile));
		Files.Emplace(MoveTemp(BaseFile));

		auto Result = RunPreprocess(Engine, Files);
		LogProcessedCode(Result, TEXT("TopologicalOrder"));

		AssertPreprocessSucceeded(*TestRunner, Result);
		AssertModuleCount(*TestRunner, Result, 3);
		AssertErrorCount(*TestRunner, Result, 0);
		AssertNoDiagnostics(*TestRunner, Result);

		ASSERT_THAT(AreEqual(
			FString(TEXT("Tests.Preprocessor.ImportTopology.Base -> Tests.Preprocessor.ImportTopology.Shared -> Tests.Preprocessor.ImportTopology.Consumer")),
			Result.ModuleOrder(),
			TEXT("Module order should be Base -> Shared -> Consumer")));

		const FAngelscriptModuleDesc* BaseModule = AssertModuleExists(
			*TestRunner, Result, TEXT("Tests.Preprocessor.ImportTopology.Base"));
		const FAngelscriptModuleDesc* SharedModule = AssertModuleExists(
			*TestRunner, Result, TEXT("Tests.Preprocessor.ImportTopology.Shared"));
		const FAngelscriptModuleDesc* ConsumerModule = AssertModuleExists(
			*TestRunner, Result, TEXT("Tests.Preprocessor.ImportTopology.Consumer"));

		if (BaseModule != nullptr)
		{
			AssertImportCount(*TestRunner, *BaseModule, 0);
		}

		if (SharedModule != nullptr)
		{
			AssertImportCount(*TestRunner, *SharedModule, 1);
			AssertModuleImports(*TestRunner, *SharedModule, TEXT("Tests.Preprocessor.ImportTopology.Base"));
			AssertModuleCodeNotContains(*TestRunner, Result, *SharedModule,
				TEXT("import Tests.Preprocessor.ImportTopology.Base;"));
		}

		if (ConsumerModule != nullptr)
		{
			AssertImportCount(*TestRunner, *ConsumerModule, 1);
			AssertModuleImports(*TestRunner, *ConsumerModule, TEXT("Tests.Preprocessor.ImportTopology.Shared"));
			AssertModuleCodeNotContains(*TestRunner, Result, *ConsumerModule,
				TEXT("import Tests.Preprocessor.ImportTopology.Shared;"));
		}

		}
	}

	void AutomaticWarningRespectsConfig()
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture Engine(*TestRunner);
        if (!Engine.EnsurePreprocessOwner()) return;
		{

		if (!this->Assert.IsTrue(
			Engine.ShouldUseAutomaticImportMethod(),
			TEXT("Should run with automatic imports enabled")))
		{
			return;
		}

		UAngelscriptSettings* Settings = GetMutableDefault<UAngelscriptSettings>();
		if (!this->Assert.IsNotNull(Settings, TEXT("Should access mutable settings")))
		{
			return;
		}

		const bool PreviousWarnSetting = Settings->bWarnOnManualImportStatements;
		ON_SCOPE_EXIT { Settings->bWarnOnManualImportStatements = PreviousWarnSetting; };

		struct FWarningTestCase
		{
			const TCHAR* Label;
			bool bWarnOnManualImport;
			int32 ExpectedWarningCount;
		};

		const TArray<FWarningTestCase> Cases = {
			{TEXT("WarningsEnabled"), true, 1},
			{TEXT("WarningsDisabled"), false, 0},
		};

		for (const FWarningTestCase& Case : Cases)
		{
			Settings->bWarnOnManualImportStatements = Case.bWarnOnManualImport;
			Engine.ResetDiagnostics();

			FFixtureFile ProviderFile(TEXT("Tests/Preprocessor/ImportMode/Shared.as"), TEXT(R"(
int SharedValue()
{
    return 11;
}
)"));

			FFixtureFile ConsumerFile(TEXT("Tests/Preprocessor/ImportMode/Consumer.as"), TEXT(R"(
import Tests.Preprocessor.ImportMode.Shared;
int Entry()
{
    return SharedValue();
}
)"));

			TArray<FFixtureFile> Files;
			Files.Emplace(MoveTemp(ProviderFile));
			Files.Emplace(MoveTemp(ConsumerFile));

			auto Result = RunPreprocess(Engine, Files, {}, /*bDisableAutomaticImports=*/ false);
			LogProcessedCode(Result, *FString::Printf(TEXT("AutomaticWarning_%s"), Case.Label));

			ASSERT_THAT(IsTrue(
				Result.bSuccess,
				FString::Printf(TEXT("%s should preprocess successfully"), Case.Label)));
			ASSERT_THAT(AreEqual(
				2,
				Result.Modules.Num(),
				FString::Printf(TEXT("%s should emit two modules"), Case.Label)));
			ASSERT_THAT(AreEqual(
				0,
				Result.ErrorCount,
				FString::Printf(TEXT("%s should emit no errors"), Case.Label)));
			ASSERT_THAT(AreEqual(
				Case.ExpectedWarningCount,
				Result.AllDiagnostics.Num(),
				FString::Printf(TEXT("%s should emit expected warning count"), Case.Label)));

			const FAngelscriptModuleDesc* ConsumerModule = Result.FindModule(
				TEXT("Tests.Preprocessor.ImportMode.Consumer"));
			if (ConsumerModule != nullptr)
			{
				AssertImportCount(*TestRunner, *ConsumerModule, 1);
				AssertModuleImports(*TestRunner, *ConsumerModule,
					TEXT("Tests.Preprocessor.ImportMode.Shared"));
				AssertModuleCodeNotContains(*TestRunner, Result, *ConsumerModule,
					TEXT("import Tests.Preprocessor.ImportMode.Shared;"));
			}

			if (Case.bWarnOnManualImport && Result.AllDiagnostics.Num() > 0)
			{
				ASSERT_THAT(IsFalse(
					Result.AllDiagnostics[0].bIsError,
					FString::Printf(TEXT("%s warning should not be an error"), Case.Label)));
				ASSERT_THAT(IsTrue(
					Result.AllDiagnostics[0].Message.Contains(
						TEXT("Automatic imports are active, import statements will be ignored.")),
					FString::Printf(TEXT("%s warning should mention automatic imports"), Case.Label)));
			}
		}

		}
	}

	void ImportInsideConditionalBranch()
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture Engine(*TestRunner);
        if (!Engine.EnsurePreprocessOwner()) return;
		{

		FFixtureFile SharedFile(TEXT("Tests/Preprocessor/ImportConditional/Shared.as"), TEXT(R"(
int SharedValue()
{
    return 42;
}
)"));

		FFixtureFile ConsumerFile(TEXT("Tests/Preprocessor/ImportConditional/Consumer.as"), TEXT(R"(
#ifdef USESHARED
import Tests.Preprocessor.ImportConditional.Shared;
#endif
int Entry()
{
#ifdef USESHARED
    return SharedValue();
#else
    return 99;
#endif
}
)"));

		// Case 1: USESHARED=true → import is active
		{
			TArray<FFixtureFile> Files;
			Files.Emplace(TEXT("Tests/Preprocessor/ImportConditional/Shared.as"), TEXT(R"(
int SharedValue()
{
    return 42;
}
)"));
			Files.Emplace(TEXT("Tests/Preprocessor/ImportConditional/Consumer.as"), TEXT(R"(
#ifdef USESHARED
import Tests.Preprocessor.ImportConditional.Shared;
#endif
int Entry()
{
#ifdef USESHARED
    return SharedValue();
#else
    return 99;
#endif
}
)"));

			auto Result = RunPreprocess(Engine, Files, {{TEXT("USESHARED"), true}});
			LogProcessedCode(Result, TEXT("ImportConditional_Active"));

			AssertPreprocessSucceeded(*TestRunner, Result);
			AssertModuleCount(*TestRunner, Result, 2);

			const FAngelscriptModuleDesc* Consumer = Result.FindModule(
				TEXT("Tests.Preprocessor.ImportConditional.Consumer"));
			if (Consumer != nullptr)
			{
				AssertImportCount(*TestRunner, *Consumer, 1);
				AssertModuleImports(*TestRunner, *Consumer,
					TEXT("Tests.Preprocessor.ImportConditional.Shared"));
				AssertModuleCodeContains(*TestRunner, Result, *Consumer, TEXT("return SharedValue();"));
				AssertModuleCodeNotContains(*TestRunner, Result, *Consumer, TEXT("return 99;"));
			}
		}

		// Case 2: USESHARED=false → import is in dead branch, ignored
		{
			TArray<FFixtureFile> Files2;
			Files2.Emplace(TEXT("Tests/Preprocessor/ImportConditional/Shared2.as"), TEXT(R"(
int SharedValue()
{
    return 42;
}
)"));
			Files2.Emplace(TEXT("Tests/Preprocessor/ImportConditional/Consumer2.as"), TEXT(R"(
#ifdef USESHARED
import Tests.Preprocessor.ImportConditional.Shared2;
#endif
int Entry()
{
#ifdef USESHARED
    return SharedValue();
#else
    return 99;
#endif
}
)"));

			auto Result2 = RunPreprocess(Engine, Files2, {{TEXT("USESHARED"), false}});
			LogProcessedCode(Result2, TEXT("ImportConditional_Dead"));

			AssertPreprocessSucceeded(*TestRunner, Result2);

			const FAngelscriptModuleDesc* Consumer2 = Result2.FindModule(
				TEXT("Tests.Preprocessor.ImportConditional.Consumer2"));
			if (Consumer2 != nullptr)
			{
				AssertImportCount(*TestRunner, *Consumer2, 0);
				AssertModuleCodeContains(*TestRunner, Result2, *Consumer2, TEXT("return 99;"));
				AssertModuleCodeNotContains(*TestRunner, Result2, *Consumer2, TEXT("SharedValue"));
			}
		}

		}
	}

	void WideImportGraph()
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture Engine(*TestRunner);
        if (!Engine.EnsurePreprocessOwner()) return;
		{

		// Graph: Root has no imports. A/B/C all import Root. Consumer imports A, B, C.
		// Expected order: Root → A/B/C (any order) → Consumer
		FFixtureFile RootFile(TEXT("Tests/Preprocessor/WideGraph/Root.as"), TEXT(R"(
int RootValue()
{
    return 1;
}
)"));

		FFixtureFile FileA(TEXT("Tests/Preprocessor/WideGraph/A.as"), TEXT(R"(
import Tests.Preprocessor.WideGraph.Root;
int ValueA()
{
    return RootValue() + 10;
}
)"));

		FFixtureFile FileB(TEXT("Tests/Preprocessor/WideGraph/B.as"), TEXT(R"(
import Tests.Preprocessor.WideGraph.Root;
int ValueB()
{
    return RootValue() + 20;
}
)"));

		FFixtureFile FileC(TEXT("Tests/Preprocessor/WideGraph/C.as"), TEXT(R"(
import Tests.Preprocessor.WideGraph.Root;
int ValueC()
{
    return RootValue() + 30;
}
)"));

		FFixtureFile ConsumerFile(TEXT("Tests/Preprocessor/WideGraph/Consumer.as"), TEXT(R"(
import Tests.Preprocessor.WideGraph.A;
import Tests.Preprocessor.WideGraph.B;
import Tests.Preprocessor.WideGraph.C;
int Entry()
{
    return ValueA() + ValueB() + ValueC();
}
)"));

		// Add in reverse order to test topological sort
		TArray<FFixtureFile> Files;
		Files.Emplace(MoveTemp(ConsumerFile));
		Files.Emplace(MoveTemp(FileC));
		Files.Emplace(MoveTemp(FileB));
		Files.Emplace(MoveTemp(FileA));
		Files.Emplace(MoveTemp(RootFile));

		auto Result = RunPreprocess(Engine, Files);
		LogProcessedCode(Result, TEXT("WideImportGraph"));

		AssertPreprocessSucceeded(*TestRunner, Result);
		AssertModuleCount(*TestRunner, Result, 5);
		AssertErrorCount(*TestRunner, Result, 0);
		AssertNoDiagnostics(*TestRunner, Result);

		// Root should be first (no deps), Consumer should be last (depends on all)
		ASSERT_THAT(AreEqual(
			FString(TEXT("Tests.Preprocessor.WideGraph.Root")),
			Result.Modules[0]->ModuleName,
			TEXT("First module should be Root")));
		ASSERT_THAT(AreEqual(
			FString(TEXT("Tests.Preprocessor.WideGraph.Consumer")),
			Result.Modules[4]->ModuleName,
			TEXT("Last module should be Consumer")));

		// Consumer should import exactly A, B, C
		const FAngelscriptModuleDesc* Consumer = Result.FindModule(TEXT("Tests.Preprocessor.WideGraph.Consumer"));
		if (Consumer != nullptr)
		{
			AssertImportCount(*TestRunner, *Consumer, 3);
			AssertModuleImports(*TestRunner, *Consumer, TEXT("Tests.Preprocessor.WideGraph.A"));
			AssertModuleImports(*TestRunner, *Consumer, TEXT("Tests.Preprocessor.WideGraph.B"));
			AssertModuleImports(*TestRunner, *Consumer, TEXT("Tests.Preprocessor.WideGraph.C"));
		}

		}
	}

};

TEST_CASE("AngelscriptBind.Bindings.PreprocessorImports.CircularDependencyReportsChain", "[Bindings][PreprocessorImports]")
{
	FBindFixture_RuntimePreprocessorImportTests_PreprocessorImports_0 FixtureInstance;
	FixtureInstance.CircularDependencyReportsChain();
}
TEST_CASE("AngelscriptBind.Bindings.PreprocessorImports.AutomaticModeManualImportCompatibility", "[Bindings][PreprocessorImports]")
{
	FBindFixture_RuntimePreprocessorImportTests_PreprocessorImports_0 FixtureInstance;
	FixtureInstance.AutomaticModeManualImportCompatibility();
}
TEST_CASE("AngelscriptBind.Bindings.PreprocessorImports.MissingSemicolonReportsSyntax", "[Bindings][PreprocessorImports]")
{
	FBindFixture_RuntimePreprocessorImportTests_PreprocessorImports_0 FixtureInstance;
	FixtureInstance.MissingSemicolonReportsSyntax();
}
TEST_CASE("AngelscriptBind.Bindings.PreprocessorImports.TrailingBlockCommentDoesNotPolluteModuleName", "[Bindings][PreprocessorImports]")
{
	FBindFixture_RuntimePreprocessorImportTests_PreprocessorImports_0 FixtureInstance;
	FixtureInstance.TrailingBlockCommentDoesNotPolluteModuleName();
}
TEST_CASE("AngelscriptBind.Bindings.PreprocessorImports.DuplicateStatementsDeduplicateDependency", "[Bindings][PreprocessorImports]")
{
	FBindFixture_RuntimePreprocessorImportTests_PreprocessorImports_0 FixtureInstance;
	FixtureInstance.DuplicateStatementsDeduplicateDependency();
}
TEST_CASE("AngelscriptBind.Bindings.PreprocessorImports.TopologicalOrderRespectsDependencyChain", "[Bindings][PreprocessorImports]")
{
	FBindFixture_RuntimePreprocessorImportTests_PreprocessorImports_0 FixtureInstance;
	FixtureInstance.TopologicalOrderRespectsDependencyChain();
}
TEST_CASE("AngelscriptBind.Bindings.PreprocessorImports.AutomaticWarningRespectsConfig", "[Bindings][PreprocessorImports]")
{
	FBindFixture_RuntimePreprocessorImportTests_PreprocessorImports_0 FixtureInstance;
	FixtureInstance.AutomaticWarningRespectsConfig();
}
TEST_CASE("AngelscriptBind.Bindings.PreprocessorImports.ImportInsideConditionalBranch", "[Bindings][PreprocessorImports]")
{
	FBindFixture_RuntimePreprocessorImportTests_PreprocessorImports_0 FixtureInstance;
	FixtureInstance.ImportInsideConditionalBranch();
}
TEST_CASE("AngelscriptBind.Bindings.PreprocessorImports.WideImportGraph", "[Bindings][PreprocessorImports]")
{
	FBindFixture_RuntimePreprocessorImportTests_PreprocessorImports_0 FixtureInstance;
	FixtureInstance.WideImportGraph();
}

}
#endif
