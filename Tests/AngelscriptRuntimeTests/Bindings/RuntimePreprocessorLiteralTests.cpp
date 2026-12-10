#include "RuntimePreprocessorTestUtils.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptSourceLiteralFile
{
using namespace AngelscriptPreprocessorTestUtils;

struct FBindFixture_RuntimePreprocessorLiteralTests_SourceLiterals_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{

	void NameLiteralRoundTrip()
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture Engine(*TestRunner);
		{

		static const FName ModuleName(TEXT("Tests.Preprocessor.Literals.NameLiteralRoundTrip"));
		ON_SCOPE_EXIT { Engine.DiscardModule(*ModuleName.ToString()); };

		const FString RelativeScriptPath = TEXT("Tests/Preprocessor/Literals/NameLiteralRoundTrip.as");
		const FString ScriptSource = TEXT(R"AS(
int Entry()
{
	FName A = FName("Alpha");
	FName B = FName("Alpha");
	FName C = FName("Beta");
	return A == B && A != C ? 42 : 0;
}
)AS");

		FFixtureFile File(RelativeScriptPath, ScriptSource);
		auto Result = RunPreprocess(Engine, File);
		LogProcessedCode(Result, TEXT("NameLiteralRoundTrip"));

		AssertPreprocessSucceeded(*TestRunner, Result);
		AssertModuleCount(*TestRunner, Result, 1);
		AssertNoDiagnostics(*TestRunner, Result);

		const FAngelscriptModuleDesc* Module = AssertModuleExists(
			*TestRunner, Result, TEXT("Tests.Preprocessor.Literals.NameLiteralRoundTrip"));
		if (Module != nullptr)
		{
			const FString Code = Result.JoinedCode(*Module);
			ASSERT_THAT(IsTrue(Code.Contains(TEXT("FName(\"Alpha\")")), TEXT("Single-pass AST preserves raw FName(\"Alpha\") text")));
			ASSERT_THAT(IsTrue(Code.Contains(TEXT("FName(\"Beta\")")), TEXT("Single-pass AST preserves raw FName(\"Beta\") text")));
			ASSERT_THAT(IsFalse(Code.Contains(TEXT("__STATIC_NAME(")), TEXT("Single-pass AST does not rewrite FName literals in source text")));
		}

		// Compile and execute
		Engine.ResetDiagnostics();
		FCompileObservation Summary;
		const bool bCompiled = CompileModuleWithSummary(
			&Engine, ECompileType::SoftReloadOnly, ModuleName,
			RelativeScriptPath, ScriptSource, true, Summary, true);

		ASSERT_THAT(IsTrue(bCompiled, TEXT("Should compile")));
		ASSERT_THAT(IsTrue(Summary.bUsedPreprocessor, TEXT("Should use preprocessor")));
		ASSERT_THAT(AreEqual(0, Summary.Diagnostics.Num(), TEXT("No compile diagnostics")));

		int32 EntryResult = 0;
		const bool bExecuted = bCompiled
			&& ExecuteIntFunction(&Engine, RelativeScriptPath, ModuleName, TEXT("int Entry()"), EntryResult);
		ASSERT_THAT(IsTrue(bExecuted, TEXT("Should execute")));
		if (bExecuted)
		{
			ASSERT_THAT(AreEqual(42, EntryResult, TEXT("Name equality check → 42")));
		}

		}
	}

	void PrefixedLiteralsRequireTokenBoundary()
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture Engine(*TestRunner);
		{

		struct FBoundaryCase
		{
			const TCHAR* Label;
			const TCHAR* RelativePath;
			const TCHAR* Source;
			const TCHAR* PreservedToken;
			const TCHAR* UnexpectedRewrite;
			int32 ErrorRow;
		};

		const TArray<FBoundaryCase> Cases = {
			{
				TEXT("Name literal boundary"),
				TEXT("Tests/Preprocessor/Literals/PrefixedNameBoundary.as"),
				TEXT("void Probe()\n{\n    Actionn\"Tag\";\n}\n"),
				TEXT("Actionn\"Tag\""),
				TEXT("__STATIC_NAME("),
				3
			},
			{
				TEXT("Format string boundary"),
				TEXT("Tests/Preprocessor/Literals/PrefixedFormatBoundary.as"),
				TEXT("void Probe()\n{\n    Valuef\"{123}\";\n}\n"),
				TEXT("Valuef\"{123}\""),
				TEXT("(FString()"),
				3
			}
		};

		for (const FBoundaryCase& Case : Cases)
		{
			FFixtureFile File(Case.RelativePath, Case.Source);
			auto Result = RunPreprocess(Engine, File);
			LogProcessedCode(Result, *FString::Printf(TEXT("PrefixedBoundary_%s"), Case.Label));

			AssertPreprocessSucceeded(*TestRunner, Result);
			AssertModuleCount(*TestRunner, Result, 1);

			const FAngelscriptModuleDesc* Module = Result.Modules.Num() > 0 ? &Result.Modules[0].Get() : nullptr;
			if (Module != nullptr)
			{
				const FString Code = Result.JoinedCode(*Module);
				ASSERT_THAT(IsTrue(
					Code.Contains(Case.PreservedToken),
					FString::Printf(TEXT("%s: should preserve malformed token"), Case.Label)));
				ASSERT_THAT(IsFalse(
					Code.Contains(Case.UnexpectedRewrite),
					FString::Printf(TEXT("%s: should NOT rewrite to helper"), Case.Label)));
			}

			// Verify it fails at compile time (not preprocess)
			Engine.ResetDiagnostics();
			FCompileObservation Summary;
			FString FixtureModuleName = FPaths::ChangeExtension(FString(Case.RelativePath), TEXT(""))
				.Replace(TEXT("/"), TEXT("."));
			const bool bCompiled = CompileModuleWithSummary(
				&Engine, ECompileType::SoftReloadOnly, FName(*FixtureModuleName),
				Case.RelativePath, Case.Source, true, Summary, true);

			ASSERT_THAT(IsFalse(
				bCompiled,
				FString::Printf(TEXT("%s: should fail at compile"), Case.Label)));
			ASSERT_THAT(IsTrue(
				Summary.Diagnostics.Num() > 0,
				FString::Printf(TEXT("%s: should have compile diagnostics"), Case.Label)));

			Engine.DiscardModule(*FixtureModuleName);
		}

		}
	}

	void FormatStringExpansion()
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture Engine(*TestRunner);
		{

		static const FName ModuleName(TEXT("Tests.Preprocessor.Literals.FormatStringExpansion"));
		ON_SCOPE_EXIT { Engine.DiscardModule(*ModuleName.ToString()); };

		const FString RelativeScriptPath = TEXT("Tests/Preprocessor/Literals/FormatStringExpansion.as");
		const FString ScriptSource = TEXT(R"AS(
FString BuildGreeting(FString Name)
{
	return FString::Format("Hello {0}!", Name);
}
int Entry()
{
	return BuildGreeting("World").Len();
}
)AS");

		FFixtureFile File(RelativeScriptPath, ScriptSource);
		auto Result = RunPreprocess(Engine, File);
		LogProcessedCode(Result, TEXT("FormatStringExpansion"));

		AssertPreprocessSucceeded(*TestRunner, Result);
		AssertModuleCount(*TestRunner, Result, 1);
		AssertNoDiagnostics(*TestRunner, Result);

		const FAngelscriptModuleDesc* Module = AssertModuleExists(
			*TestRunner, Result, TEXT("Tests.Preprocessor.Literals.FormatStringExpansion"));
		if (Module != nullptr)
		{
			const FString Code = Result.JoinedCode(*Module);
			// Single-pass AST preserves raw FString::Format syntax without text rewrite
			ASSERT_THAT(IsTrue(Code.Contains(TEXT("FString::Format(\"Hello {0}!\", Name)")), TEXT("Single-pass AST preserves raw FString::Format text")));
		}

		// Compile and execute
		Engine.ResetDiagnostics();
		FCompileObservation Summary;
		const bool bCompiled = CompileModuleWithSummary(
			&Engine, ECompileType::SoftReloadOnly, ModuleName,
			RelativeScriptPath, ScriptSource, true, Summary, true);

		ASSERT_THAT(IsTrue(bCompiled, TEXT("Should compile")));
		ASSERT_THAT(IsTrue(Summary.bUsedPreprocessor, TEXT("Should use preprocessor")));

		int32 EntryResult = 0;
		const bool bExecuted = bCompiled
			&& ExecuteIntFunction(&Engine, RelativeScriptPath, ModuleName, TEXT("int Entry()"), EntryResult);
		ASSERT_THAT(IsTrue(bExecuted, TEXT("Should execute")));
		if (bExecuted)
		{
			// "Hello World!" = 12 chars
			ASSERT_THAT(AreEqual(12, EntryResult, TEXT("f-string should produce 'Hello World!' → Len 12")));
		}

		}
	}

private:
	static TArray<int32> ExtractStaticNameIndices(const FString& ProcessedCode)
	{
		static const FString Marker(TEXT("__STATIC_NAME("));
		TArray<int32> Indices;
		int32 SearchFrom = 0;
		while (true)
		{
			const int32 MarkerIndex = ProcessedCode.Find(Marker, ESearchCase::CaseSensitive, ESearchDir::FromStart, SearchFrom);
			if (MarkerIndex == INDEX_NONE) break;
			const int32 NumberStart = MarkerIndex + Marker.Len();
			const int32 NumberEnd = ProcessedCode.Find(TEXT(")"), ESearchCase::CaseSensitive, ESearchDir::FromStart, NumberStart);
			if (NumberEnd == INDEX_NONE) break;
			Indices.Add(FCString::Atoi(*ProcessedCode.Mid(NumberStart, NumberEnd - NumberStart)));
			SearchFrom = NumberEnd + 1;
		}
		return Indices;
	}
};

TEST_CASE("AngelscriptBind.Bindings.SourceLiterals.NameLiteralRoundTrip", "[Bindings][SourceLiterals]")
{
	FBindFixture_RuntimePreprocessorLiteralTests_SourceLiterals_0 FixtureInstance;
	FixtureInstance.NameLiteralRoundTrip();
}
TEST_CASE("AngelscriptBind.Bindings.SourceLiterals.PrefixedLiteralsRequireTokenBoundary", "[Bindings][SourceLiterals]")
{
	FBindFixture_RuntimePreprocessorLiteralTests_SourceLiterals_0 FixtureInstance;
	FixtureInstance.PrefixedLiteralsRequireTokenBoundary();
}
TEST_CASE("AngelscriptBind.Bindings.SourceLiterals.FormatStringExpansion", "[Bindings][SourceLiterals]")
{
	FBindFixture_RuntimePreprocessorLiteralTests_SourceLiterals_0 FixtureInstance;
	FixtureInstance.FormatStringExpansion();
}

}
#endif
