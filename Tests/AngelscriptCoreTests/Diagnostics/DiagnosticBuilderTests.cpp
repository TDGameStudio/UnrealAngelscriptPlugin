#include "TestHarness.h"
#include "NativeEngineTestSupport.h"

#include "as_builder.h"
#include "as_bytecode_emitter.h"
#include "as_bytecode_image.h"
#include "as_compile_output.h"

namespace
{
	struct FSourceExecutionInput
	{
		TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources;
		AS_NAMESPACE_QUALIFIER asSBuilderOptions Options;

		explicit FSourceExecutionInput(const FString& Source)
		{
			Sources.Add(AngelscriptNativeEngineTest::MakeSharedSource(TEXT("Main.as"), Source));
			Options.StableScope = TEXT("vm-source");
		}
	};

	static const AS_NAMESPACE_QUALIFIER asSDiagnosticGroup* FindGroup(
		const AS_NAMESPACE_QUALIFIER asCDiagnosticResult& Result,
		asUINT DiagnosticID)
	{
		for (const AS_NAMESPACE_QUALIFIER asSDiagnosticGroup& Group : Result.GetGroups())
		{
			if (Group.Primary.DiagnosticID == DiagnosticID)
			{
				return &Group;
			}
		}
		return nullptr;
	}
}

TEST_CASE("AngelscriptCore.Diagnostics.DiagnosticsBuilder.SingleRootThroughCompileOutput", "[Diagnostics][DiagnosticsBuilder]")
{
	AS_NAMESPACE_QUALIFIER asSBuilderOptions Options;
	Options.StableScope = TEXT("builder-diagnostics");
	Options.Diagnostics.bSuppressDisplay = true;
	TUniquePtr<AS_NAMESPACE_QUALIFIER asCCompileOutput> Output;
	{
		AS_NAMESPACE_QUALIFIER asCBuilder Builder(
			AngelscriptNativeEngineTest::MakeSourceList(
				TEXT("Typo.as"),
				TEXT("int F(){ int Count=1; return Cout; }")),
			Options);
		CHECK_FALSE(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed));
		Output = Builder.TakeCompileOutput();
		REQUIRE((Output.Get()) != nullptr);
	}
	const TSharedRef<const AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe> Result =
		Output->GetDiagnosticResult();
	CHECK(Result->HasLanguageFailure());
	REQUIRE((Result->GetVisibleGroups().Num()) == (0));
	const AS_NAMESPACE_QUALIFIER asSDiagnosticGroup* Group = FindGroup(
		*Result,
		static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::UnresolvedReference));
	REQUIRE((Group) != nullptr);
	REQUIRE((Group->Notes.Num()) == (1));
	CHECK((Group->Notes[0].DiagnosticID) == (static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::DidYouMean)));
	REQUIRE((Group->Fixes.Num()) == (1));
	CHECK((FindGroup(
		*Result,
		static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::BuilderStage))) == nullptr);
	CHECK((FindGroup(*Result, 3003)) == nullptr);
	REQUIRE((Output->GetDiagnostics().Num()) == (0));
}

TEST_CASE("AngelscriptCore.Diagnostics.DiagnosticsBuilder.EmissionDetailReachesConsumer", "[Diagnostics][DiagnosticsBuilder]")
{
	FSourceExecutionInput Input(TEXT("int Run() { return 42; }"));
	AS_NAMESPACE_QUALIFIER asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsFrozen));
	AS_NAMESPACE_QUALIFIER asSByteCodeEmissionOptions EmissionOptions;
	EmissionOptions.MaxFrameDWords = 1;
	TUniquePtr<AS_NAMESPACE_QUALIFIER asCByteCodeImage> Image;
	const AS_NAMESPACE_QUALIFIER asSByteCodeEmissionResult Emitted = AS_NAMESPACE_QUALIFIER asEmitByteCodeImage(
		Builder.GetCompilationSession(),
		Builder.GetDefinitions(),
		EmissionOptions,
		Image);
	CHECK((Emitted.EmissionStatus) == (AS_NAMESPACE_QUALIFIER asEByteCodeEmissionStatus::ResourceLimit));
	AS_NAMESPACE_QUALIFIER asSBuilderStageResult Ingested;
	AS_NAMESPACE_QUALIFIER asIngestByteCodeEmissionResult(Ingested, Emitted);
	CHECK(Ingested.bHasEmission);
	CHECK((Ingested.EmissionStatus) == (Emitted.EmissionStatus));
	CHECK(Ingested.EmissionFailure.FunctionKey == Emitted.Failure.FunctionKey);
	CHECK((Ingested.EmissionFailure.NodeKind) == (Emitted.Failure.NodeKind));
	CHECK((Ingested.EmissionFailure.StableSourceKey) == (Emitted.Failure.StableSourceKey));
	CHECK((Ingested.EmissionFailure.StableFragmentKey) == (Emitted.Failure.StableFragmentKey));
	CHECK(Ingested.EmissionFailure.Diagnostics.Num() > 0);

	FSourceExecutionInput SuccessInput(TEXT("int Run() { return 42; }"));
	AS_NAMESPACE_QUALIFIER asCBuilder Success(SuccessInput.Sources, SuccessInput.Options);
	CHECK(Success.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::ByteCodeEmitted));
	const AS_NAMESPACE_QUALIFIER asSBuilderStageResult* Stage =
		Success.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage::ByteCodeEmitted);
	REQUIRE((Stage) != nullptr);
	CHECK(Stage->bHasEmission);
	CHECK((Stage->EmissionStatus) == (AS_NAMESPACE_QUALIFIER asEByteCodeEmissionStatus::Succeeded));
}

TEST_CASE("AngelscriptCore.Diagnostics.DiagnosticsBuilder.NonpoisoningRejectedRequest", "[Diagnostics][DiagnosticsBuilder]")
{
	AS_NAMESPACE_QUALIFIER asSBuilderOptions Options;
	Options.StableScope = TEXT("builder-diagnostics");
	AS_NAMESPACE_QUALIFIER asCBuilder Builder(
		AngelscriptNativeEngineTest::MakeSourceList(TEXT("Ok.as"), TEXT("int G(){ return 2; }")),
		Options);
	CHECK(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::SourceReady));
	CHECK((Builder.GetStage()) == (AS_NAMESPACE_QUALIFIER asEBuilderStage::SourceReady));
	CHECK_FALSE(Builder.RunStage(AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed));
	CHECK((Builder.GetStage()) == (AS_NAMESPACE_QUALIFIER asEBuilderStage::SourceReady));
	CHECK((Builder.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed)) == nullptr);
	CHECK(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsFrozen));
	REQUIRE((Builder.GetDefinitions()) != nullptr);

	AS_NAMESPACE_QUALIFIER asCBuilder Hidden(
		AngelscriptNativeEngineTest::MakeSourceList(
			TEXT("Typo.as"),
			TEXT("int F(){ int Count=1; return Cout; }")),
		Options);
	CHECK_FALSE(Hidden.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsFrozen));
	CHECK((Hidden.GetDefinitions()) == nullptr);
	CHECK(Hidden.CaptureDiagnosticResult()->HasLanguageFailure());
}
