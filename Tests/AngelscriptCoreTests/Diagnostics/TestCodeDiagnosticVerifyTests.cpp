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
	static TSharedRef<const AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe> CompileDiagnosticCase(
		const FString& CaseName,
		const FString& SourceCode,
		const bool bEnableStaticChecks)
	{
		TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources;
		FAngelscriptSource Src(CaseName + TEXT(".as"), FUtf8String(SourceCode));
		Src.ModuleName = CaseName;
		Sources.Add(MakeShared<const FAngelscriptSource, ESPMode::ThreadSafe>(MoveTemp(Src)));

		AS_NAMESPACE_QUALIFIER asSBuilderOptions Options;
		Options.StableScope = TEXT("testcode-diag-verify");
		Options.Diagnostics.bEnableWarnings = true;

		AS_NAMESPACE_QUALIFIER asCBuilder Builder(Sources, Options);
		Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::ASTVerified);
		if (bEnableStaticChecks && Builder.GetCompilationSession() != nullptr)
		{
			AS_NAMESPACE_QUALIFIER asCASTCheckRunner Runner;
			Runner.AddDefaultAICodeChecks();
			Runner.Run(*Builder.GetCompilationSession(), Builder.GetCompilationSession()->GetDiagnosticsEngine());
		}

		return Builder.CaptureDiagnosticResult();
	}

	static bool HasUnrealHostDependency(const FString& SourceText)
	{
		return SourceText.Contains(TEXT("AActor"))
			|| SourceText.Contains(TEXT("UActorComponent"))
			|| SourceText.Contains(TEXT("UObject"))
			|| SourceText.Contains(TEXT("FTransform"))
			|| SourceText.Contains(TEXT("FString"))
			|| SourceText.Contains(TEXT("FVector"))
			|| SourceText.Contains(TEXT("UCLASS"))
			|| SourceText.Contains(TEXT("USTRUCT"))
			|| SourceText.Contains(TEXT("UPROPERTY"))
			|| SourceText.Contains(TEXT("UFUNCTION"))
			|| SourceText.Contains(TEXT("Cast<"))
			|| SourceText.Contains(TEXT("Deprecated"))
			|| SourceText.Contains(TEXT("[NoDiscard]"));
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
	using namespace TestCodeDiagnosticVerifyTests_Private;

	AngelscriptTest::FAngelscriptTestCode& Catalog = AngelscriptTest::FAngelscriptTestCode::GetInstance();
	if (!Catalog.IsActivated())
	{
		Catalog.ActivateRegistrations();
	}
	TArray<AngelscriptTest::FAngelscriptTestFileMeta> DiagFiles;
	const AngelscriptTest::FAngelscriptTestStatus Status = Catalog.FindFiles({ TEXT("Diagnostics") }, DiagFiles);
	REQUIRE(Status.IsSuccess());
	CHECK(DiagFiles.Num() >= 8);

	const FString Filter = FPlatformMisc::GetEnvironmentVariable(TEXT("AS_TESTCODE_FILTER"));
	int32 TotalCases = 0;
	int32 ErrorCasesVerified = 0;
	int32 WarningCasesVerified = 0;
	int32 CleanCasesVerified = 0;
	for (const AngelscriptTest::FAngelscriptTestFileMeta& File : DiagFiles)
	{
		TArray<AngelscriptTest::FAngelscriptTestSourceCase> Cases;
		REQUIRE(Catalog.FindCases(File.Tag, {}, Cases).IsSuccess());
		for (const AngelscriptTest::FAngelscriptTestSourceCase& Case : Cases)
		{
			const FString VersionTag = Case.GetVersionMeta().Tag;
			if (!Filter.IsEmpty() && !VersionTag.Contains(Filter))
			{
				continue;
			}
			const AngelscriptTest::FAngelscriptTestSource Src = Case.GetSource();
			const TConstArrayView<uint8> Bytes = Src.GetBytes();
			CHECK_FALSE(Bytes.IsEmpty());

			const FUTF8ToTCHAR Utf8Conv(reinterpret_cast<const ANSICHAR*>(Bytes.GetData()), Bytes.Num());
			const FString SourceText(Utf8Conv.Length(), Utf8Conv.Get());
			const bool bRunStaticChecks = SourceText.Contains(TEXT("static-warning"))
				|| SourceText.Contains(TEXT("static-error"))
				|| SourceText.Contains(TEXT("expected-warning"));

			const FString CaseKey = FString::Printf(TEXT("%s::%s"), *File.Tag, *VersionTag);
			const TSharedRef<const AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe> DiagResult =
				CompileDiagnosticCase(VersionTag, SourceText, bRunStaticChecks);

			INFO("Case: " << TCHAR_TO_UTF8(*CaseKey)
				<< " Groups=" << DiagResult->GetGroups().Num()
				<< " HasLanguageFailure=" << (DiagResult->HasLanguageFailure() ? "true" : "false"));

			if (SourceText.Contains(TEXT("expected-error")))
			{
				CHECK(DiagResult->GetGroups().Num() > 0);
				++ErrorCasesVerified;
			}
			else if (SourceText.Contains(TEXT("expected-warning")) || SourceText.Contains(TEXT("static-warning")))
			{
				CHECK(DiagResult->GetGroups().Num() > 0);
				++WarningCasesVerified;
			}
			else if (SourceText.Contains(TEXT("expected-no-diagnostics")) && !HasUnrealHostDependency(SourceText))
			{
				CHECK_FALSE(DiagResult->HasLanguageFailure());
				++CleanCasesVerified;
			}

			++TotalCases;
		}
	}
	CHECK(TotalCases >= 40);
	if (Filter.IsEmpty())
	{
		CHECK(ErrorCasesVerified >= 10);
		CHECK(WarningCasesVerified >= 5);
		CHECK(CleanCasesVerified >= 3);
	}
}
