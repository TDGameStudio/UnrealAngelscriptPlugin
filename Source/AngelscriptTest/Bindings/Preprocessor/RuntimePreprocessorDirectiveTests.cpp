#include "RuntimePreprocessorTestUtils.h"
#include "StartAngelscriptHeaders.h"
#include "frontend/Lexer/as_preprocessor.h"
#include "EndAngelscriptHeaders.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptPreprocessorDirectiveFile
{
using namespace AngelscriptPreprocessorTestUtils;

FString JoinActiveTokens(const PreprocessorTestHelpers::FSession& Session)
{
	FString Out;
	for (const TUniquePtr<asCBuilder>& Builder : Session.Builders)
	{
		if (!Builder.IsValid() || Builder->GetSourceManager() == nullptr)
		{
			continue;
		}
		const asCSourceManager& Sources = *Builder->GetSourceManager();
		for (const asSDirectiveProcessResult& Preprocessed : Builder->GetPreprocessedSources())
		{
			for (const asCToken& Token : Preprocessed.ActiveTokens)
			{
				TConstArrayView<uint8> Bytes;
				if (Sources.TryGetBytes(Token.Range, Bytes) && Bytes.Num() > 0)
				{
					if (!Out.IsEmpty())
					{
						Out += TEXT(" ");
					}
					const FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Bytes.GetData()), Bytes.Num());
					Out.AppendChars(Converter.Get(), Converter.Length());
				}
			}
		}
	}
	return Out;
}

TEST_CLASS_WITH_FLAGS(PreprocessorDirectives, "Angelscript.UnitTest.Runtime", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(IfdefRespectsBooleanFlagValue)
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture Engine(*TestRunner);
		{

		static const FName ModuleName(TEXT("Tests.Preprocessor.Directives.IfdefBooleanFlagValue"));
		ON_SCOPE_EXIT { Engine.DiscardModule(*ModuleName.ToString()); };

		const FString RelativeScriptPath = TEXT("Tests/Preprocessor/Directives/IfdefBooleanFlagValue.as");
		const FString ScriptSource = TEXT(
			"#ifdef MYFLAG\n"
			"int IfdefValue()\n"
			"{\n"
			"    return 1;\n"
			"}\n"
			"#else\n"
			"int IfdefValue()\n"
			"{\n"
			"    return 2;\n"
			"}\n"
			"#endif\n"
			"#ifndef MYFLAG\n"
			"int IfndefValue()\n"
			"{\n"
			"    return 3;\n"
			"}\n"
			"#else\n"
			"int IfndefValue()\n"
			"{\n"
			"    return 4;\n"
			"}\n"
			"#endif\n"
			"int Entry()\n"
			"{\n"
			"    return IfdefValue() * 10 + IfndefValue();\n"
			"}\n");

		FFixtureFile File(RelativeScriptPath, ScriptSource);

		auto Session = RunPreprocessSession(Engine, File, {{TEXT("MYFLAG"), false}});
		const auto& Result = Session.Result;
		LogProcessedCode(Result, TEXT("IfdefBoolean"));

		AssertPreprocessSucceeded(*TestRunner, Result);
		AssertModuleCount(*TestRunner, Result, 1);
		AssertErrorCount(*TestRunner, Result, 0);
		AssertNoDiagnostics(*TestRunner, Result);

		const FAngelscriptModuleDesc* Module = AssertModuleExists(
			*TestRunner, Result, TEXT("Tests.Preprocessor.Directives.IfdefBooleanFlagValue"));
		if (Module != nullptr)
		{
			const FString ActiveTokens = JoinActiveTokens(Session);
			ASSERT_THAT(IsTrue(ActiveTokens.Contains(TEXT("return 2 ;")), TEXT("Active tokens should keep #ifdef else branch")));
			ASSERT_THAT(IsTrue(ActiveTokens.Contains(TEXT("return 3 ;")), TEXT("Active tokens should keep #ifndef body branch")));
			ASSERT_THAT(IsFalse(ActiveTokens.Contains(TEXT("return 1")), TEXT("Active tokens should skip inactive #ifdef body")));
			ASSERT_THAT(IsFalse(ActiveTokens.Contains(TEXT("return 4")), TEXT("Active tokens should skip inactive #ifndef else")));
		}

		// Compile and execute
		FCompileObservation Summary;
		const bool bCompiled = CompileModuleWithSummary(
			&Engine, ECompileType::SoftReloadOnly, ModuleName,
			RelativeScriptPath, ScriptSource, true, Summary);

		ASSERT_THAT(IsTrue(bCompiled, TEXT("Should compile after preprocessing")));
		ASSERT_THAT(AreEqual(0, Summary.Diagnostics.Num(), TEXT("Should emit no compile diagnostics")));

		int32 EntryResult = 0;
		const bool bExecuted = bCompiled
			&& ExecuteIntFunction(&Engine, RelativeScriptPath, ModuleName, TEXT("int Entry()"), EntryResult);
		ASSERT_THAT(IsTrue(bExecuted, TEXT("Entry should execute")));
		if (bExecuted)
		{
			ASSERT_THAT(AreEqual(
				23,
				EntryResult,
				TEXT("False MYFLAG: #ifdef→else(2), #ifndef→body(3) → 23")));
		}

		}
	}

	TEST_METHOD(InactiveBranchSkipsUnknownConditions)
	{
		using namespace PreprocessorTestHelpers;

		TUniquePtr<FRuntimeLiteralFixture> OwnedEngine = CreateEditorEngine();
		if (!this->Assert.IsNotNull(OwnedEngine.Get(), TEXT("Should create editor engine")))
		{
			return;
		}

		FRuntimeLiteralFixture& Engine = *OwnedEngine;
		{
		FAngelscriptEngineScope _AutoEngineScope(*Engine.PreprocessContext());
		ON_SCOPE_EXIT
		{
			const TArray<TSharedRef<FAngelscriptModuleDesc>> _ActiveModules = Engine.GetActiveModules();
			for (const TSharedRef<FAngelscriptModuleDesc>& _Module : _ActiveModules)
			{
				Engine.DiscardModule(*_Module->ModuleName);
			}
		};

		ASSERT_THAT(IsTrue(
			FAngelscriptEngine::ShouldUseEditorScriptsForCurrentContext(),
			TEXT("Should run with EDITOR flag enabled")));

		static const FName ModuleName(TEXT("Tests.Preprocessor.Directives.InactiveUnknownConditions"));
		ON_SCOPE_EXIT { Engine.DiscardModule(*ModuleName.ToString()); };

		const FString RelativeScriptPath = TEXT("Tests/Preprocessor/Directives/InactiveUnknownConditions.as");
		const FString ScriptSource = TEXT(
			"#if EDITOR\n"
			"int Entry()\n"
			"{\n"
			"    return 7;\n"
			"}\n"
			"#else\n"
			"#if UNKNOWN_FLAG\n"
			"int Entry()\n"
			"{\n"
			"    return 1;\n"
			"}\n"
			"#elif UNKNOWN_FLAG\n"
			"int Entry()\n"
			"{\n"
			"    return 2;\n"
			"}\n"
			"#else\n"
			"int Entry()\n"
			"{\n"
			"    return 3;\n"
			"}\n"
			"#endif\n"
			"#endif\n");

		FFixtureFile File(RelativeScriptPath, ScriptSource);

		auto Session = RunPreprocessSession(Engine, File);
		const auto& Result = Session.Result;
		LogProcessedCode(Result, TEXT("InactiveBranchSkipsUnknown"));

		AssertPreprocessSucceeded(*TestRunner, Result);
		AssertModuleCount(*TestRunner, Result, 1);
		AssertErrorCount(*TestRunner, Result, 0);
		AssertDiagnosticNotContains(*TestRunner, Result, TEXT("unknown preprocessor flag"));

		const FAngelscriptModuleDesc* Module = Result.FindModule(
			TEXT("Tests.Preprocessor.Directives.InactiveUnknownConditions"));
		if (Module != nullptr)
		{
			const FString ActiveTokens = JoinActiveTokens(Session);
			ASSERT_THAT(IsTrue(ActiveTokens.Contains(TEXT("return 7 ;")), TEXT("Active tokens should keep EDITOR branch")));
			ASSERT_THAT(IsFalse(ActiveTokens.Contains(TEXT("UNKNOWN_FLAG")), TEXT("Active tokens should omit inactive directive text")));
			ASSERT_THAT(IsFalse(ActiveTokens.Contains(TEXT("return 3")), TEXT("Active tokens should skip inactive else branch")));
		}

		// Compile and execute through the full pipeline
		Engine.ResetDiagnostics();
		FCompileObservation Summary;
		const bool bCompiled = CompileModuleWithSummary(
			&Engine, ECompileType::SoftReloadOnly, ModuleName,
			RelativeScriptPath, ScriptSource, true, Summary, true);

		ASSERT_THAT(IsTrue(bCompiled, TEXT("Should compile successfully")));
		ASSERT_THAT(IsTrue(Summary.bUsedPreprocessor, TEXT("Should report preprocessor usage")));

		const bool bSummaryHasInvalidCondition = Summary.Diagnostics.ContainsByPredicate(
			[](const FCompileDiagnosticObservation& D)
			{ return D.Message.Contains(TEXT("Invalid preprocessor condition")); });
		ASSERT_THAT(IsFalse(bSummaryHasInvalidCondition, TEXT("Compile summary should not report invalid-condition")));

		int32 EntryResult = 0;
		const bool bExecuted = bCompiled
			&& ExecuteIntFunction(&Engine, RelativeScriptPath, ModuleName, TEXT("int Entry()"), EntryResult);
		ASSERT_THAT(IsTrue(bExecuted, TEXT("Entry should execute")));
		if (bExecuted)
		{
			ASSERT_THAT(AreEqual(7, EntryResult, TEXT("Active EDITOR branch should return 7")));
		}

		}
	}

	TEST_METHOD(ElifShortCircuitsAfterTakenBranch)
	{
		using namespace PreprocessorTestHelpers;

		TUniquePtr<FRuntimeLiteralFixture> OwnedEngine = CreateEditorEngine();
		if (!this->Assert.IsNotNull(OwnedEngine.Get(), TEXT("Should create editor engine")))
		{
			return;
		}

		FRuntimeLiteralFixture& Engine = *OwnedEngine;
		{
		FAngelscriptEngineScope _AutoEngineScope(*Engine.PreprocessContext());
		ON_SCOPE_EXIT
		{
			const TArray<TSharedRef<FAngelscriptModuleDesc>> _ActiveModules = Engine.GetActiveModules();
			for (const TSharedRef<FAngelscriptModuleDesc>& _Module : _ActiveModules)
			{
				Engine.DiscardModule(*_Module->ModuleName);
			}
		};

		static const FName ModuleName(TEXT("Tests.Preprocessor.Directives.ElifShortCircuitsAfterTakenBranch"));
		ON_SCOPE_EXIT { Engine.DiscardModule(*ModuleName.ToString()); };

		const FString RelativeScriptPath = TEXT("Tests/Preprocessor/Directives/ElifShortCircuitsAfterTakenBranch.as");
		const FString ScriptSource = TEXT(
			"#if EDITOR\n"
			"int Entry()\n"
			"{\n"
			"    return 7;\n"
			"}\n"
			"#elif UNKNOWN_FLAG\n"
			"int Entry()\n"
			"{\n"
			"    return 9;\n"
			"}\n"
			"#else\n"
			"int Entry()\n"
			"{\n"
			"    return 3;\n"
			"}\n"
			"#endif\n");

		FFixtureFile File(RelativeScriptPath, ScriptSource);

		auto Session = RunPreprocessSession(Engine, File);
		const auto& Result = Session.Result;
		LogProcessedCode(Result, TEXT("ElifShortCircuits"));

		AssertPreprocessSucceeded(*TestRunner, Result);
		AssertModuleCount(*TestRunner, Result, 1);
		AssertErrorCount(*TestRunner, Result, 0);
		AssertNoDiagnostics(*TestRunner, Result);

		const FAngelscriptModuleDesc* Module = Result.FindModule(
			TEXT("Tests.Preprocessor.Directives.ElifShortCircuitsAfterTakenBranch"));
		if (Module != nullptr)
		{
			const FString ActiveTokens = JoinActiveTokens(Session);
			ASSERT_THAT(IsTrue(ActiveTokens.Contains(TEXT("return 7 ;")), TEXT("Active tokens should keep taken EDITOR branch")));
			ASSERT_THAT(IsFalse(ActiveTokens.Contains(TEXT("UNKNOWN_FLAG")), TEXT("Active tokens should omit short-circuited #elif condition")));
			ASSERT_THAT(IsFalse(ActiveTokens.Contains(TEXT("return 9")), TEXT("Active tokens should omit short-circuited #elif body")));
			ASSERT_THAT(IsFalse(ActiveTokens.Contains(TEXT("return 3")), TEXT("Active tokens should omit untaken #else body")));
		}

		// Compile and execute
		Engine.ResetDiagnostics();
		FCompileObservation Summary;
		const bool bCompiled = CompileModuleWithSummary(
			&Engine, ECompileType::SoftReloadOnly, ModuleName,
			RelativeScriptPath, ScriptSource, true, Summary, true);

		ASSERT_THAT(IsTrue(bCompiled, TEXT("Should compile successfully")));
		ASSERT_THAT(IsTrue(Summary.bUsedPreprocessor, TEXT("Should report preprocessor usage")));
		ASSERT_THAT(AreEqual(0, Summary.Diagnostics.Num(), TEXT("Should emit no compile diagnostics")));

		int32 EntryResult = 0;
		const bool bExecuted = bCompiled
			&& ExecuteIntFunction(&Engine, RelativeScriptPath, ModuleName, TEXT("int Entry()"), EntryResult);
		ASSERT_THAT(IsTrue(bExecuted, TEXT("Entry should execute")));
		if (bExecuted)
		{
			ASSERT_THAT(AreEqual(7, EntryResult, TEXT("Active EDITOR branch should return 7")));
		}

		}
	}

	TEST_METHOD(StringLiteralDoesNotTriggerDirectiveLexer)
	{
		using namespace PreprocessorTestHelpers;

		TUniquePtr<FRuntimeLiteralFixture> OwnedEngine = CreateEditorEngine();
		if (!this->Assert.IsNotNull(OwnedEngine.Get(), TEXT("Should create editor engine")))
		{
			return;
		}

		FRuntimeLiteralFixture& Engine = *OwnedEngine;
		{
		FAngelscriptEngineScope _AutoEngineScope(*Engine.PreprocessContext());
		ON_SCOPE_EXIT
		{
			const TArray<TSharedRef<FAngelscriptModuleDesc>> _ActiveModules = Engine.GetActiveModules();
			for (const TSharedRef<FAngelscriptModuleDesc>& _Module : _ActiveModules)
			{
				Engine.DiscardModule(*_Module->ModuleName);
			}
		};

		static const FName ModuleName(TEXT("Tests.Preprocessor.Directives.StringLiteralDoesNotTriggerDirectiveLexer"));
		ON_SCOPE_EXIT { Engine.DiscardModule(*ModuleName.ToString()); };

		const FString RelativeScriptPath = TEXT("Tests/Preprocessor/Directives/StringLiteralDoesNotTriggerDirectiveLexer.as");
		const FString ScriptSource = TEXT(R"AS(
FString BuildMarker()
{
	return "debug #if RELEASE #else keep";
}
int Entry()
{
	return BuildMarker() == "debug #if RELEASE #else keep" ? 42 : 0;
}
)AS");

		FFixtureFile File(RelativeScriptPath, ScriptSource);

		auto Result = RunPreprocess(Engine, File);
		LogProcessedCode(Result, TEXT("StringLiteralDirective"));

		AssertPreprocessSucceeded(*TestRunner, Result);
		AssertErrorCount(*TestRunner, Result, 0);
		AssertNoDiagnostics(*TestRunner, Result);

		const FAngelscriptModuleDesc* Module = Result.FindModule(
			TEXT("Tests.Preprocessor.Directives.StringLiteralDoesNotTriggerDirectiveLexer"));
		if (Module != nullptr)
		{
			AssertModuleCodeContains(*TestRunner, Result, *Module,
				TEXT("\"debug #if RELEASE #else keep\""));
		}

		// Compile and execute
		Engine.ResetDiagnostics();
		FCompileObservation Summary;
		const bool bCompiled = CompileModuleWithSummary(
			&Engine, ECompileType::SoftReloadOnly, ModuleName,
			RelativeScriptPath, ScriptSource, true, Summary, true);

		ASSERT_THAT(IsTrue(bCompiled, TEXT("Should compile successfully")));
		ASSERT_THAT(AreEqual(0, Summary.Diagnostics.Num(), TEXT("Should emit no compile diagnostics")));

		int32 EntryResult = 0;
		const bool bExecuted = bCompiled
			&& ExecuteIntFunction(&Engine, RelativeScriptPath, ModuleName, TEXT("int Entry()"), EntryResult);
		ASSERT_THAT(IsTrue(bExecuted, TEXT("Entry should execute")));
		if (bExecuted)
		{
			ASSERT_THAT(AreEqual(42, EntryResult, TEXT("String comparison should match → 42")));
		}

		}
	}

	TEST_METHOD(CompoundConditionReportsUnsupportedSyntax)
	{
		using namespace PreprocessorTestHelpers;


		FRuntimeLiteralFixture Engine(*TestRunner);
		{

		const FString RelativeScriptPath = TEXT("Tests/Preprocessor/Directives/CompoundConditionReportsUnsupportedSyntax.as");
		const FString ValidCompoundSource = TEXT(
			"#if EDITOR && TEST\n"
			"int Entry()\n"
			"{\n"
			"    return 7;\n"
			"}\n"
			"#endif\n");

		FFixtureFile ValidFile(RelativeScriptPath, ValidCompoundSource);
		auto ValidSession = RunPreprocessSession(Engine, ValidFile, {{TEXT("EDITOR"), true}, {TEXT("TEST"), true}});
		LogProcessedCode(ValidSession.Result, TEXT("CompoundCondition_Valid"));

		AssertPreprocessFailed(*TestRunner, ValidSession.Result);
		AssertDiagnosticContains(*TestRunner, ValidSession.Result, TEXT("Invalid preprocessor condition"));

		const FString MalformedSource = TEXT(
			"#if EDITOR TEST\n"
			"int Entry()\n"
			"{\n"
			"    return 7;\n"
			"}\n"
			"#endif\n");

		FFixtureFile MalformedFile(TEXT("Tests/Preprocessor/Directives/MalformedCompoundCondition.as"), MalformedSource);
		auto Result = RunPreprocess(Engine, MalformedFile, {{TEXT("EDITOR"), true}, {TEXT("TEST"), true}});
		LogProcessedCode(Result, TEXT("CompoundCondition_Malformed"));

		AssertPreprocessFailed(*TestRunner, Result);
		AssertErrorCount(*TestRunner, Result, 1);
		AssertDiagnosticContains(*TestRunner, Result, TEXT("malformed preprocessor condition"));
		AssertDiagnosticAt(*TestRunner, Result, TEXT("malformed preprocessor condition"), 1, 12);
		for (const TSharedRef<FAngelscriptModuleDesc>& Module : Result.Modules)
		{
			ASSERT_THAT(IsTrue(Module->bCompileError, TEXT("Malformed compound condition should mark module with compile error")));
			ASSERT_THAT(IsTrue(Module->Classes.IsEmpty(), TEXT("Malformed compound condition should not declare classes")));
		}

		}
	}

	TEST_METHOD(StructuralErrorsReportStableDiagnostics)
	{
		using namespace PreprocessorTestHelpers;


		FRuntimeLiteralFixture Engine(*TestRunner);
		{

		struct FDirectiveErrorCase
		{
			const TCHAR* Label;
			const TCHAR* RelativePath;
			const TCHAR* Source;
			const TCHAR* ExpectedMessage;
			int32 ExpectedRow;
		};

		const TArray<FDirectiveErrorCase> Cases = {
			{
				TEXT("Isolated #elif"),
				TEXT("Tests/Preprocessor/DirectiveErrors/InvalidElif.as"),
				TEXT("#elif EDITOR\nint Value = 1;\n"),
				TEXT("unexpected #elif"),
				1
			},
			{
				TEXT("Isolated #else"),
				TEXT("Tests/Preprocessor/DirectiveErrors/InvalidElse.as"),
				TEXT("#else\nint Value = 1;\n"),
				TEXT("unexpected #else"),
				1
			},
			{
				TEXT("Isolated #endif"),
				TEXT("Tests/Preprocessor/DirectiveErrors/InvalidEndif.as"),
				TEXT("#endif\nint Value = 1;\n"),
				TEXT("unexpected #endif"),
				1
			},
			{
				TEXT("Missing #endif"),
				TEXT("Tests/Preprocessor/DirectiveErrors/MissingEndif.as"),
				TEXT("#if EDITOR\nint Value = 1;\n"),
				TEXT("missing #endif"),
				1
			}
		};

		for (const FDirectiveErrorCase& Case : Cases)
		{
			Engine.ResetDiagnostics();
			Engine.ClearEmittedDiagnostics();

			FFixtureFile File(Case.RelativePath, Case.Source);

			auto Result = RunPreprocess(Engine, File);
			LogProcessedCode(Result, *FString::Printf(TEXT("StructuralError_%s"), Case.Label));

			ASSERT_THAT(IsFalse(
				Result.bSuccess,
				FString::Printf(TEXT("%s should fail preprocessing"), Case.Label)));
			ASSERT_THAT(AreEqual(
				1,
				Result.ErrorCount,
				FString::Printf(TEXT("%s should emit exactly one error"), Case.Label)));
			AssertDiagnosticContains(*TestRunner, Result, Case.ExpectedMessage);
			AssertDiagnosticAt(*TestRunner, Result, Case.ExpectedMessage, Case.ExpectedRow, 1);
			for (const TSharedRef<FAngelscriptModuleDesc>& Module : Result.Modules)
			{
				ASSERT_THAT(IsTrue(
					Module->bCompileError,
					FString::Printf(TEXT("%s should mark module with compile error"), Case.Label)));
				ASSERT_THAT(IsTrue(
					Module->Classes.IsEmpty(),
					FString::Printf(TEXT("%s should not declare classes"), Case.Label)));
			}
		}

		}
	}

	TEST_METHOD(TabSeparatedDirectiveParsing)
	{
		using namespace PreprocessorTestHelpers;

		TUniquePtr<FRuntimeLiteralFixture> OwnedEngine = CreateEditorEngine();
		if (!this->Assert.IsNotNull(OwnedEngine.Get(), TEXT("Should create editor engine")))
		{
			return;
		}

		FRuntimeLiteralFixture& Engine = *OwnedEngine;
		{
		FAngelscriptEngineScope _AutoEngineScope(*Engine.PreprocessContext());
		ON_SCOPE_EXIT
		{
			const TArray<TSharedRef<FAngelscriptModuleDesc>> _ActiveModules = Engine.GetActiveModules();
			for (const TSharedRef<FAngelscriptModuleDesc>& _Module : _ActiveModules)
			{
				Engine.DiscardModule(*_Module->ModuleName);
			}
		};

		static const FName ModuleName(TEXT("Game.Preprocessor.Directives.TabSeparatedDirectiveParsing"));
		ON_SCOPE_EXIT { Engine.DiscardModule(*ModuleName.ToString()); };

		const FString RelativeScriptPath = TEXT("Game/Preprocessor/Directives/TabSeparatedDirectiveParsing.as");
		const FString ScriptSource = TEXT(
			"#if\tEDITOR\n"
			"#ifdef\tEDITOR\n"
			"int Entry()\n"
			"{\n"
			"    return 74;\n"
			"}\n"
			"#else\n"
			"int Entry()\n"
			"{\n"
			"    return 704;\n"
			"}\n"
			"#endif\n"
			"#else\n"
			"int Entry()\n"
			"{\n"
			"    return 0;\n"
			"}\n"
			"#endif\n"
			"#restrict usage allow\tGame.*\n"
			);

		FFixtureFile File(RelativeScriptPath, ScriptSource);

		auto Session = RunPreprocessSession(Engine, File);
		const auto& Result = Session.Result;
		LogProcessedCode(Result, TEXT("TabSeparated"));

		AssertPreprocessSucceeded(*TestRunner, Result);
		AssertModuleCount(*TestRunner, Result, 1);
		AssertErrorCount(*TestRunner, Result, 0);
		AssertNoDiagnostics(*TestRunner, Result);

		const FAngelscriptModuleDesc* Module = Result.FindModule(
			TEXT("Game.Preprocessor.Directives.TabSeparatedDirectiveParsing"));
		if (Module != nullptr)
		{
			const FString ActiveTokens = JoinActiveTokens(Session);
			ASSERT_THAT(IsTrue(ActiveTokens.Contains(TEXT("return 74 ;")), TEXT("Active tokens should keep nested EDITOR branch")));
			ASSERT_THAT(IsTrue(ActiveTokens.Contains(TEXT("int Entry ( )")), TEXT("Active tokens should keep Entry signature")));
			ASSERT_THAT(IsFalse(ActiveTokens.Contains(TEXT("return 704")), TEXT("Active tokens should omit inner else branch")));
			ASSERT_THAT(IsFalse(ActiveTokens.Contains(TEXT("return 0")), TEXT("Active tokens should omit outer else branch")));
			ASSERT_THAT(IsFalse(ActiveTokens.Contains(TEXT("#if")), TEXT("Active tokens should not include #if directives")));
			ASSERT_THAT(IsFalse(ActiveTokens.Contains(TEXT("#restrict")), TEXT("Active tokens should not include #restrict directives")));

#if WITH_EDITOR
			ASSERT_THAT(AreEqual(
				1,
				Module->UsageRestrictions.Num(),
				TEXT("Should record one usage restriction")));
			if (Module->UsageRestrictions.Num() == 1)
			{
				ASSERT_THAT(IsTrue(Module->UsageRestrictions[0].bIsAllow, TEXT("Should be an allow restriction")));
				ASSERT_THAT(AreEqual(FString(TEXT("Game.*")), Module->UsageRestrictions[0].Pattern, TEXT("Pattern should be Game.*")));
			}
#endif
		}

		// Compile and execute
		Engine.ResetDiagnostics();
		FCompileObservation Summary;
		const bool bCompiled = CompileModuleWithSummary(
			&Engine, ECompileType::SoftReloadOnly, ModuleName,
			RelativeScriptPath, ScriptSource, true, Summary, true);

		ASSERT_THAT(IsTrue(bCompiled, TEXT("Should compile successfully")));
		ASSERT_THAT(IsTrue(Summary.bUsedPreprocessor, TEXT("Should report preprocessor usage")));
		ASSERT_THAT(AreEqual(0, Summary.Diagnostics.Num(), TEXT("Should emit no compile diagnostics")));

		int32 EntryResult = 0;
		const bool bExecuted = bCompiled
			&& ExecuteIntFunction(&Engine, RelativeScriptPath, ModuleName, TEXT("int Entry()"), EntryResult);
		ASSERT_THAT(IsTrue(bExecuted, TEXT("Entry should execute")));
		if (bExecuted)
		{
			ASSERT_THAT(AreEqual(74, EntryResult, TEXT("Nested tab-separated EDITOR branch should return 74")));
		}

		}
	}

	TEST_METHOD(IncludeDirectiveProducesDeterministicResult)
	{
		using namespace PreprocessorTestHelpers;

		static const FString ExpectedDiagnostic(TEXT("unsupported #include"));


		FRuntimeLiteralFixture Engine(*TestRunner);
		{

		static const FName ModuleName(TEXT("Tests.Preprocessor.Directives.IncludeDirectiveProducesDeterministicResult"));
		const FString RelativeScriptPath = TEXT("Tests/Preprocessor/Directives/IncludeDirectiveProducesDeterministicResult.as");
		const FString ScriptSource = TEXT(
			"#include \"Shared.as\"\n"
			"int Entry()\n"
			"{\n"
			"    return 42;\n"
			"}\n");

		FFixtureFile File(RelativeScriptPath, ScriptSource);

		auto Result = RunPreprocess(Engine, File);
		LogProcessedCode(Result, TEXT("IncludeDirective"));

		AssertPreprocessFailed(*TestRunner, Result);
		AssertErrorCount(*TestRunner, Result, 1);
		AssertDiagnosticContains(*TestRunner, Result, ExpectedDiagnostic);
		AssertDiagnosticAt(*TestRunner, Result, ExpectedDiagnostic, 1);

		// Verify it also fails through the compile pipeline
		Engine.ResetDiagnostics();
		FCompileObservation Summary;
		const bool bCompiled = CompileModuleWithSummary(
			&Engine, ECompileType::SoftReloadOnly, ModuleName,
			RelativeScriptPath, ScriptSource, true, Summary, true);

		ASSERT_THAT(IsFalse(bCompiled, TEXT("Should fail through compile pipeline")));
		ASSERT_THAT(IsTrue(Summary.bUsedPreprocessor, TEXT("Should report preprocessor usage")));
		ASSERT_THAT(AreEqual(ECompileResult::Error, Summary.CompileResult, TEXT("CompileResult should be Error")));
		ASSERT_THAT(AreEqual(0, Summary.CompiledModuleCount, TEXT("Should not compile any module")));

		// Verify the same diagnostic is collected by the compile-trace summary.
		// Note: CompileModuleWithSummary uses an internal preprocessor instance,
		// so the per-engine Diagnostics map is not the right place to look —
		// the summary's Diagnostics array is.
		const bool bSummaryHasIncludeDiag = Summary.Diagnostics.ContainsByPredicate(
			[](const FCompileDiagnosticObservation& D)
			{ return D.bIsError && D.Message.Contains(ExpectedDiagnostic); });
		ASSERT_THAT(IsTrue(
			bSummaryHasIncludeDiag,
			TEXT("Compile-trace summary should record the #include diagnostic")));

		}
	}

	TEST_METHOD(DeeplyNestedConditionals)
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture Engine(*TestRunner);
		{

		const FString RelativeScriptPath = TEXT("Tests/Preprocessor/Directives/DeeplyNestedConditionals.as");
		const FString ScriptSource = TEXT(
			"#ifdef OUTER\n"
			"  #ifdef MIDDLE\n"
			"    #ifdef INNER\n"
			"    int Entry() { return 1; }\n"
			"    #else\n"
			"    int Entry() { return 2; }\n"
			"    #endif\n"
			"  #else\n"
			"  int Entry() { return 3; }\n"
			"  #endif\n"
			"#else\n"
			"  #ifndef MIDDLE\n"
			"    #ifdef INNER\n"
			"    int Entry() { return 4; }\n"
			"    #else\n"
			"    int Entry() { return 5; }\n"
			"    #endif\n"
			"  #else\n"
			"  int Entry() { return 6; }\n"
			"  #endif\n"
			"#endif\n");

		// OUTER=false → #else branch → MIDDLE not defined → #ifndef taken → INNER=true → return 4
		FFixtureFile File(RelativeScriptPath, ScriptSource);
		auto Session = RunPreprocessSession(Engine, File,
			{{TEXT("OUTER"), false}, {TEXT("MIDDLE"), false}, {TEXT("INNER"), true}});
		const auto& Result = Session.Result;
		LogProcessedCode(Result, TEXT("DeeplyNested_Custom"));

		AssertPreprocessSucceeded(*TestRunner, Result);
		AssertModuleCount(*TestRunner, Result, 1);
		AssertErrorCount(*TestRunner, Result, 0);
		AssertNoDiagnostics(*TestRunner, Result);

		FAngelscriptModuleDesc* Module = AssertModuleExists(
			*TestRunner, Result, TEXT("Tests.Preprocessor.Directives.DeeplyNestedConditionals"));
		if (Module != nullptr)
		{
			const FString ActiveTokens = JoinActiveTokens(Session);
			ASSERT_THAT(IsTrue(ActiveTokens.Contains(TEXT("return 4 ;")), TEXT("Custom flags should activate return 4 branch")));
			ASSERT_THAT(IsFalse(ActiveTokens.Contains(TEXT("return 1")), TEXT("Custom flags should skip return 1 branch")));
			ASSERT_THAT(IsFalse(ActiveTokens.Contains(TEXT("return 2")), TEXT("Custom flags should skip return 2 branch")));
			ASSERT_THAT(IsFalse(ActiveTokens.Contains(TEXT("return 3")), TEXT("Custom flags should skip return 3 branch")));
			ASSERT_THAT(IsFalse(ActiveTokens.Contains(TEXT("return 5")), TEXT("Custom flags should skip return 5 branch")));
			ASSERT_THAT(IsFalse(ActiveTokens.Contains(TEXT("return 6")), TEXT("Custom flags should skip return 6 branch")));
		}

		// Cross-check: with no flag overrides, the default-undefined path
		// (OUTER undef → #else; MIDDLE undef → #ifndef true; INNER undef → #else)
		// should select 'return 5;'. This validates that flag overrides actually
		// drove the result above, instead of being a no-op.
		auto DefaultSession = RunPreprocessSession(Engine, File);
		const auto& DefaultResult = DefaultSession.Result;
		LogProcessedCode(DefaultResult, TEXT("DeeplyNested_Default"));
		AssertPreprocessSucceeded(*TestRunner, DefaultResult);
		FAngelscriptModuleDesc* DefaultModule = AssertModuleExists(
			*TestRunner, DefaultResult, TEXT("Tests.Preprocessor.Directives.DeeplyNestedConditionals"));
		if (DefaultModule != nullptr)
		{
			const FString DefaultActiveTokens = JoinActiveTokens(DefaultSession);
			ASSERT_THAT(IsTrue(DefaultActiveTokens.Contains(TEXT("return 5 ;")), TEXT("Default flags should activate return 5 branch")));
			ASSERT_THAT(IsFalse(DefaultActiveTokens.Contains(TEXT("return 4")), TEXT("Default flags should skip return 4 branch")));
		}

		}
	}

private:
    TUniquePtr<FRuntimeLiteralFixture> CreateEditorEngine()
    {
        auto Fixture = MakeUnique<FRuntimeLiteralFixture>(*TestRunner);
        if (!Fixture->EnsurePreprocessOwner()) return nullptr;
        FAngelscriptEngineScope Scope(*Fixture->PreprocessContext());
        if (!TestRunner->TestTrue(TEXT("New Runtime preprocessing context enables Editor scripts"), FAngelscriptEngine::ShouldUseEditorScriptsForCurrentContext())) return nullptr;
        return Fixture;
    }
};
}
#endif
