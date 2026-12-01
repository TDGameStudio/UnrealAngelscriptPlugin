#include "TestHarness.h"
#include "NativeEngineTestSupport.h"

#include "as_builder.h"
#include "frontend/Basic/as_diagnostics.h"
#include "frontend/Basic/as_verify_diagnostic_consumer.h"
#include "frontend/Sema/as_ast_checks.h"

#include "Containers/Set.h"

TEST_CASE("AngelscriptCore.Diagnostics.ClangStyle.FormatClangWithTabUtf8RelatedAndFixIt", "[Diagnostics][ClangStyle]")
{
	// Verify Tab expansion, UTF-8 Chinese display width, RelatedRanges (~), and FixIt preview alignment.
	const FString Source = TEXT("\tFString 名称 = Missing + Other;");
	AS_NAMESPACE_QUALIFIER asCSourceFileID FileID;
	const AS_NAMESPACE_QUALIFIER asCSourceManager Manager =
		AngelscriptNativeEngineTest::MakeSourceManager(TEXT("Player.as"), Source, &FileID);

	TConstArrayView<uint8> Bytes;
	REQUIRE(Manager.TryGetBytes(FileID, Bytes));
	const FString Utf8Check = Source;
	(void)Utf8Check;

	// Locate byte offsets of "Missing" and "Other" in the UTF-8 buffer.
	auto FindAsciiOffset = [&Bytes](const char* Needle) -> asUINT
	{
		const int32 NeedleLen = FCStringAnsi::Strlen(Needle);
		for (int32 I = 0; I + NeedleLen <= Bytes.Num(); ++I)
		{
			if (FMemory::Memcmp(Bytes.GetData() + I, Needle, NeedleLen) == 0)
			{
				return static_cast<asUINT>(I);
			}
		}
		return MAX_uint32;
	};

	const asUINT MissingBegin = FindAsciiOffset("Missing");
	const asUINT OtherBegin = FindAsciiOffset("Other");
	REQUIRE(MissingBegin != MAX_uint32);
	REQUIRE(OtherBegin != MAX_uint32);

	AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine Engine(Manager);
	AS_NAMESPACE_QUALIFIER asCDiagnosticFragment Fragment = Engine.CreateFragment(TEXT("sema"));

	AS_NAMESPACE_QUALIFIER asSDiagnosticGroup Group;
	Group.Primary.DiagnosticID = static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::UnresolvedReference);
	Group.Primary.PrimaryRange = Manager.MakeRange(FileID, MissingBegin, MissingBegin + 7);
	Group.Primary.RelatedRanges.Add(Manager.MakeRange(FileID, OtherBegin, OtherBegin + 5));
	Group.Primary.Arguments.Add(AS_NAMESPACE_QUALIFIER asSDiagnosticArgument::FromText(TEXT("Missing")));
	Group.Primary.FixIts.Add(AS_NAMESPACE_QUALIFIER asSDiagnosticFixIt::FromText(
		Manager.MakeRange(FileID, MissingBegin, MissingBegin + 7),
		TEXT("DefaultName")));
	REQUIRE(Fragment.ReportGroup(MoveTemp(Group)));
	REQUIRE(Engine.Submit(MoveTemp(Fragment)));

	const TSharedRef<const AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe> Result =
		Engine.CaptureResult();
	const AS_NAMESPACE_QUALIFIER asCDiagnosticRenderer Renderer;
	const FString Rendered = Renderer.FormatClang(*Result, 0);

	// Must contain Clang-style error code, line gutter, readable Chinese (not \xE5),
	// exact column alignment for ^~~~~~~ under Missing and ~~~~~ under Other, and FixIt line.
	CHECK(Rendered.Contains(TEXT("Player.as:1:")));
	CHECK(Rendered.Contains(TEXT("error[AS4003]: unresolved reference 'Missing'")));
	CHECK(Rendered.Contains(TEXT("   1 |     FString 名称 = Missing + Other;")));
	CHECK_FALSE(Rendered.Contains(TEXT("\\xE5")));
	// Display columns: "    " (4) + "FString " (8) + "名称" (4) + " = " (3) = 19 spaces before ^~~~~~~
	// Then " + " (3 spaces) before ~~~~~
	CHECK(Rendered.Contains(TEXT("     |                    ^~~~~~~   ~~~~~")));
	CHECK(Rendered.Contains(TEXT("     |                    DefaultName")));
}

TEST_CASE("AngelscriptCore.Diagnostics.ClangStyle.ChainedConsumerAndPolicyPromotion", "[Diagnostics][ClangStyle]")
{
	AS_NAMESPACE_QUALIFIER asCSourceFileID FileID;
	const AS_NAMESPACE_QUALIFIER asCSourceManager Manager =
		AngelscriptNativeEngineTest::MakeSourceManager(TEXT("Warn.as"), TEXT("int UnusedVar = 1;"), &FileID);

	AS_NAMESPACE_QUALIFIER asSDiagnosticOptions Options;
	Options.PerWarningGroupPolicy.Add(
		AS_NAMESPACE_QUALIFIER asEDiagnosticWarningGroup::Unused,
		AS_NAMESPACE_QUALIFIER asEDiagnosticPolicy::Error);

	AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine Engine(Manager, Options);
	AS_NAMESPACE_QUALIFIER asCDiagnosticFragment Fragment = Engine.CreateFragment(TEXT("sema"));
	Fragment.Diag(
		Manager.MakeRange(FileID, 4, 13),
		static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::UnusedName))
		<< FStringView(TEXT("UnusedVar"));
	REQUIRE(Engine.Submit(MoveTemp(Fragment)));

	AS_NAMESPACE_QUALIFIER asCCollectingDiagnosticConsumer CollectorA;
	AS_NAMESPACE_QUALIFIER asCCollectingDiagnosticConsumer CollectorB;
	AS_NAMESPACE_QUALIFIER asCChainedDiagnosticConsumer Chain;
	Chain.AddConsumer(&CollectorA);
	Chain.AddConsumer(&CollectorB);
	Engine.EmitTo(Chain);

	REQUIRE(CollectorA.GetRecords().Num() == 1);
	REQUIRE(CollectorB.GetRecords().Num() == 1);
	CHECK(CollectorA.GetRecords()[0].Severity == AS_NAMESPACE_QUALIFIER asEDiagnosticSeverity::Error);

	const TSharedRef<const AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe> Result =
		Engine.CaptureResult();
	CHECK(Result->HasWarningPolicyFailure());

	const AS_NAMESPACE_QUALIFIER asCDiagnosticRenderer Renderer;
	const FString Rendered = Renderer.FormatAllClang(*Result);
	CHECK(Rendered.Contains(TEXT("error[AS4201][-Wunused]: unused name 'UnusedVar'")));
}

TEST_CASE("AngelscriptCore.Diagnostics.ClangStyle.VerifyDiagnosticConsumerInlineDirectives", "[Diagnostics][ClangStyle]")
{
	const FString Source = TEXT(
		"void TestVerify()\n"
		"{\n"
		"\tUnknownSymbol; // expected-error[AS4003] {{unresolved reference 'UnknownSymbol'}}\n"
		"}\n");

	AS_NAMESPACE_QUALIFIER asSBuilderOptions Options;
	Options.StableScope = TEXT("VerifyConsumerTest");
	const TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources =
		AngelscriptNativeEngineTest::MakeSourceList(TEXT("Verify.as"), Source);

	AS_NAMESPACE_QUALIFIER asCBuilder Builder(Sources, Options);
	Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed);

	const TSharedRef<const AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe> Result =
		Builder.CaptureDiagnosticResult();
	AS_NAMESPACE_QUALIFIER asCVerifyDiagnosticConsumer Verifier;
	Verifier.HandleDiagnosticResult(*Result);
	INFO(TCHAR_TO_UTF8(*Verifier.FormatReport()));
	CHECK(Verifier.Passed());
	CHECK(Verifier.GetExpectations().Num() == 1);
}

TEST_CASE("AngelscriptCore.Diagnostics.ClangStyle.PresumedLocationMapping", "[Diagnostics][ClangStyle]")
{
	AS_NAMESPACE_QUALIFIER asCSourceFileID FileID;
	AS_NAMESPACE_QUALIFIER asCSourceManager Manager =
		AngelscriptNativeEngineTest::MakeSourceManager(
			TEXT("GeneratedModule.as"),
			TEXT("// header\nint Bad = Missing;\n"),
			&FileID);

	AS_NAMESPACE_QUALIFIER asSPresumedLocationMapping Mapping;
	Mapping.FileID = FileID;
	Mapping.ByteBegin = 10;
	Mapping.ByteEnd = 28;
	Mapping.PresumedFilePath = TEXT("Scripts/OriginalActor.as");
	Mapping.PresumedLine = 42;
	Mapping.PresumedColumn = 1;
	Manager.AddPresumedLocationMapping(MoveTemp(Mapping));

	AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine Engine(Manager);
	AS_NAMESPACE_QUALIFIER asCDiagnosticFragment Fragment = Engine.CreateFragment(TEXT("sema"));
	Fragment.Diag(
		Manager.MakeRange(FileID, 20, 27),
		static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::UnresolvedReference))
		<< FStringView(TEXT("Missing"));
	REQUIRE(Engine.Submit(MoveTemp(Fragment)));

	const AS_NAMESPACE_QUALIFIER asCDiagnosticRenderer Renderer;
	const FString Rendered = Renderer.FormatAllClang(*Engine.CaptureResult());
	CHECK(Rendered.Contains(TEXT("Scripts/OriginalActor.as:42:11: error[AS4003]: unresolved reference 'Missing'")));
	CHECK(Rendered.Contains(TEXT("  42 | int Bad = Missing;")));
	CHECK(Rendered.Contains(TEXT("     |           ^~~~~~~")));
}

TEST_CASE("AngelscriptCore.Diagnostics.ClangStyle.AICodeStaticChecksWithVerifyAndFixIt", "[Diagnostics][ClangStyle][StaticCheck]")
{
	const FString Source = TEXT(
		"struct FTransform { float X; }\n"
		"int AuditSample(FTransform Pose) // expected-warning[AS8005] {{parameter 'Pose' of type 'FTransform' is passed by value}}\n"
		"{\n"
		"\tif (true) // expected-warning[AS8003] {{condition in 'if' is always true}}\n"
		"\t{} // expected-warning[AS8002] {{empty 'if' statement body}}\n"
		"\treturn 1;\n"
		"\tint Dead = 2; // expected-warning[AS8001] {{unreachable code after terminating statement}} expected-warning[AS4201] {{unused name 'Dead'}}\n"
		"}\n");

	AS_NAMESPACE_QUALIFIER asSBuilderOptions Options;
	Options.StableScope = TEXT("AIStaticChecksTest");
	const TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources =
		AngelscriptNativeEngineTest::MakeSourceList(TEXT("AIAudit.as"), Source);

	AS_NAMESPACE_QUALIFIER asCBuilder Builder(Sources, Options);
	REQUIRE(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::ASTVerified));
	REQUIRE(Builder.GetCompilationSession() != nullptr);

	AS_NAMESPACE_QUALIFIER asCASTCheckRunner Runner;
	Runner.AddDefaultAICodeChecks();
	REQUIRE(Runner.Run(
		*Builder.GetCompilationSession(),
		Builder.GetCompilationSession()->GetDiagnosticsEngine()));

	const TSharedRef<const AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe> Result =
		Builder.CaptureDiagnosticResult();

	AS_NAMESPACE_QUALIFIER asCVerifyDiagnosticConsumer Verifier;
	Verifier.HandleDiagnosticResult(*Result);
	INFO(TCHAR_TO_UTF8(*Verifier.FormatReport()));
	CHECK(Verifier.Passed());
	CHECK(Verifier.GetExpectations().Num() == 5);

	const AS_NAMESPACE_QUALIFIER asCDiagnosticRenderer Renderer;
	const FString Rendered = Renderer.FormatAllClang(*Result);
	CHECK(Rendered.Contains(TEXT("warning[AS8005][-Wperformance]")));
	CHECK(Rendered.Contains(TEXT("const FTransform&")));
	CHECK(Rendered.Contains(TEXT("warning[AS8003][-Wcorrectness]")));
	CHECK(Rendered.Contains(TEXT("warning[AS8002][-Wcorrectness]")));
	CHECK(Rendered.Contains(TEXT("warning[AS8001][-Wcorrectness]")));
}

TEST_CASE("AngelscriptCore.Diagnostics.ClangStyle.MultiStageCatalogMessageMatrix", "[Diagnostics][ClangStyle][CatalogMatrix]")
{
	struct FDiagnosticCase
	{
		const TCHAR* Name;
		const TCHAR* Source;
		AS_NAMESPACE_QUALIFIER asEBuilderStage TargetStage;
		asUINT ExpectedID;
		const TCHAR* ExpectedCaretSnippet;
	};

	const FDiagnosticCase Cases[] = {
		{
			TEXT("Lexer_UnterminatedString.as"),
			TEXT("void F() { \"unterminated\n"),
			AS_NAMESPACE_QUALIFIER asEBuilderStage::Lexed,
			static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::UnterminatedString),
			TEXT("error[AS1005]: unterminated string")
		},
		{
			TEXT("Preproc_UnknownFlag.as"),
			TEXT("#if UNKNOWN_FLAG_XYZ\nvoid F() {}\n#endif\n"),
			AS_NAMESPACE_QUALIFIER asEBuilderStage::Preprocessed,
			static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::UnknownFlag),
			TEXT("error[AS2001]: unknown preprocessor flag 'UNKNOWN_FLAG_XYZ'")
		},
		{
			TEXT("Sema_UnknownType.as"),
			TEXT("NoSuchType GlobalValue;\n"),
			AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsResolved,
			static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::UnknownType),
			TEXT("error[AS4004]: unknown type 'unresolved-type'")
		},
		{
			TEXT("Sema_UnresolvedReference.as"),
			TEXT("void F() { MissingIdent; }\n"),
			AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed,
			static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::UnresolvedReference),
			TEXT("error[AS4003]: unresolved reference 'MissingIdent'")
		},
	};

	const AS_NAMESPACE_QUALIFIER asCDiagnosticRenderer Renderer;
	for (const FDiagnosticCase& Case : Cases)
	{
		AS_NAMESPACE_QUALIFIER asSBuilderOptions Options;
		Options.StableScope = Case.Name;
		AS_NAMESPACE_QUALIFIER asCBuilder Builder(
			AngelscriptNativeEngineTest::MakeSourceList(Case.Name, Case.Source),
			Options);
		Builder.RunThrough(Case.TargetStage);

		const TSharedRef<const AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe> Result =
			Builder.CaptureDiagnosticResult();
		REQUIRE(Result->GetVisibleGroups().Num() >= 1);

		bool bFoundExpectedId = false;
		for (const AS_NAMESPACE_QUALIFIER asSDiagnosticGroup& Group : Result->GetVisibleGroups())
		{
			if (Group.Primary.DiagnosticID == Case.ExpectedID)
			{
				bFoundExpectedId = true;
				break;
			}
		}
		INFO(TCHAR_TO_UTF8(*Renderer.FormatAllClang(*Result)));
		CHECK(bFoundExpectedId);

		const FString Rendered = Renderer.FormatAllClang(*Result);
		CHECK(Rendered.Contains(Case.ExpectedCaretSnippet));
		CHECK(Rendered.Contains(TEXT("^")));
		CHECK(Rendered.Contains(TEXT(" | ")));
	}
}

TEST_CASE("AngelscriptCore.Diagnostics.ClangStyle.CatalogIntegrityAudit", "[Diagnostics][ClangStyle]")
{
	const TConstArrayView<AS_NAMESPACE_QUALIFIER asSDiagnosticCatalogDescriptor> Entries =
		AS_NAMESPACE_QUALIFIER asGetDiagnosticCatalog();
	CHECK(Entries.Num() >= 200);

	TSet<asUINT> SeenIds;
	for (const AS_NAMESPACE_QUALIFIER asSDiagnosticCatalogDescriptor& Entry : Entries)
	{
		CHECK(Entry.ID != 0);
		CHECK_FALSE(SeenIds.Contains(Entry.ID));
		SeenIds.Add(Entry.ID);
		CHECK(Entry.Name != nullptr);
		CHECK(Entry.Name[0] != TEXT('\0'));
		CHECK(Entry.Format != nullptr);
		CHECK(Entry.Format[0] != TEXT('\0'));
	}
}
