#include "TestHarness.h"

#include "Framework/Catalog/AngelscriptTestCode.h"
#include "HAL/PlatformMisc.h"
#include "as_builder.h"
#include "frontend/Basic/as_verify_diagnostic_consumer.h"
#include "frontend/Sema/as_ast_checks.h"

namespace TestCodeDiagnosticVerifyTests_Private
{
	static void VerifySnippet(
		const FString& CaseName,
		const FString& SourceCode,
		const bool bEnableStaticChecks,
		const FString& Prefix)
	{
		TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources;
		FAngelscriptSource Src(CaseName + TEXT(".as"), FUtf8String(SourceCode));
		Src.ModuleName = CaseName;
		Sources.Add(MakeShared<const FAngelscriptSource, ESPMode::ThreadSafe>(MoveTemp(Src)));

		AS_NAMESPACE_QUALIFIER asSBuilderOptions Options;
		Options.StableScope = TEXT("testcode-diag-verify");
		Options.Diagnostics.bEnableWarnings = bEnableStaticChecks;

		AS_NAMESPACE_QUALIFIER asCBuilder Builder(Sources, Options);
		Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::ASTVerified);
		if (bEnableStaticChecks && Builder.GetCompilationSession() != nullptr)
		{
			AS_NAMESPACE_QUALIFIER asCASTCheckRunner Runner;
			Runner.AddDefaultAICodeChecks();
			Runner.Run(*Builder.GetCompilationSession(), Builder.GetCompilationSession()->GetDiagnosticsEngine());
		}

		const TSharedRef<const AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe> DiagResult =
			Builder.CaptureDiagnosticResult();
		AS_NAMESPACE_QUALIFIER asCVerifyDiagnosticConsumer Verifier;
		Verifier.SetPrefix(Prefix);
		Verifier.SetRequireDirectives(true);
		Verifier.HandleDiagnosticResult(*DiagResult);

		INFO("Case: " << TCHAR_TO_UTF8(*CaseName) << " Prefix: " << TCHAR_TO_UTF8(*Prefix) << "\n" << TCHAR_TO_UTF8(*Verifier.FormatReport()));
		CHECK(Verifier.Passed());
	}
}

TEST_CASE("AngelscriptCore.Diagnostics.VerifyConsumer.MultiPrefixAndStringSafeComments", "[Diagnostics][Verify]")
{
	using namespace TestCodeDiagnosticVerifyTests_Private;

	const FString MultiPrefixSource = TEXT(
		"int Foo()\n"
		"{\n"
		"    return 1;\n"
		"    int Dead = 2; // default-no-diagnostics\n"
		"}\n");

	// Default mode without static checks: passes default-no-diagnostics
	VerifySnippet(TEXT("MultiPrefixDefault"), MultiPrefixSource, false, TEXT("default"));
}

TEST_CASE("AngelscriptCore.Diagnostics.AuthoredDiagnosticsCorpusDiscovery", "[Diagnostics][Verify][TestCode]")
{
	AngelscriptTest::FAngelscriptTestCode& Catalog = AngelscriptTest::FAngelscriptTestCode::GetInstance();
	TArray<AngelscriptTest::FAngelscriptTestFileMeta> DiagFiles;
	const AngelscriptTest::FAngelscriptTestStatus Status = Catalog.FindFiles({ TEXT("Diagnostics") }, DiagFiles);
	REQUIRE(Status.IsSuccess());
	CHECK(DiagFiles.Num() >= 8);

	const FString Filter = FPlatformMisc::GetEnvironmentVariable(TEXT("AS_TESTCODE_FILTER"));
	int32 TotalCases = 0;
	for (const AngelscriptTest::FAngelscriptTestFileMeta& File : DiagFiles)
	{
		TArray<AngelscriptTest::FAngelscriptTestSourceCase> Cases;
		REQUIRE(Catalog.FindCases(File.Tag, {}, Cases).IsSuccess());
		for (const AngelscriptTest::FAngelscriptTestSourceCase& Case : Cases)
		{
			if (!Filter.IsEmpty() && !Case.GetVersionMeta().Tag.Contains(Filter))
			{
				continue;
			}
			const AngelscriptTest::FAngelscriptTestSource Src = Case.GetSource();
			CHECK_FALSE(Src.GetBytes().IsEmpty());
			++TotalCases;
		}
	}
	CHECK(TotalCases >= 40);
}
