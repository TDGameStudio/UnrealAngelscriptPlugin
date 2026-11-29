#include "frontend/Lexer/as_preprocess_result.h"
#include "frontend/Compile/as_descriptor_consumer.h"
#include "Containers/Set.h"

BEGIN_AS_NAMESPACE

void FAngelscriptPreprocessResult::RejectPublishableOutput()
	{
		State = EAngelscriptPreprocessResultState::Failed;
		Modules.Reset();
		DeclarationDependencies = {};
		BodyInvalidation = {};
	}

FAngelscriptPreprocessResult asCompileDeclarations(
	const asCSourceManager& SourceManager,
	const asCPreprocessorConfiguration& Configuration,
	asCDiagnosticsEngine& InDiagnostics,
	TConstArrayView<asSSemanticSourceInput> Sources,
	FString StableScope,
	int32 WorkerCount)
{
	asCDiagnosticsEngine* Diagnostics = &InDiagnostics;
	asCPreprocessor Preprocessor(SourceManager, Configuration, InDiagnostics);
	FAngelscriptPreprocessResult Result;
	Result.ConfigurationDigest = Configuration.GetDigest();

	asCSourceRange PrimaryRange;
	if (!Sources.IsEmpty() && !Sources[0].RawTokens.IsEmpty())
	{
		PrimaryRange = Sources[0].RawTokens[0].Range;
	}
	auto ReportAssemblyError = [&](FString Message)
	{
		if (!Diagnostics) return;
		asCDiagnosticFragment Fragment = Diagnostics->CreateFragment(TEXT("semantic-result"));
		asSDiagnosticRecord Record;
		Record.DiagnosticID = 3003;
		Record.Severity = asEDiagnosticSeverity::Error;
		Record.PrimaryRange = PrimaryRange;
		Record.Arguments.Add(asSDiagnosticArgument::FromText(Message));
		Fragment.Report(MoveTemp(Record));
		Diagnostics->Submit(MoveTemp(Fragment));
	};
	auto CollectDiagnostics = [&]()
	{
		if (!Diagnostics) return;
		asCCollectingDiagnosticConsumer Consumer;
		Diagnostics->EmitTo(Consumer);
		Result.Diagnostics.Reset();
		for (const asSDiagnosticRecord& Record : Consumer.GetRecords()) Result.Diagnostics.Add(Record);
	};
	auto Fail = [&](FString Message)
	{
		if (!Message.IsEmpty()) ReportAssemblyError(MoveTemp(Message));
		CollectDiagnostics();
		Result.RejectPublishableOutput();
		return MoveTemp(Result);
	};

	if (!Diagnostics || !SourceManager.IsReady() || Sources.IsEmpty() || StableScope.IsEmpty() || WorkerCount <= 0)
	{
		return Fail(TEXT("invalid-semantic-input"));
	}

	Result.SemanticSession = MakeShared<asCCompilationSession>(SourceManager, *Diagnostics, MoveTemp(StableScope));
	TSet<FString> LogicalSourceKeys;
	bool bCollected = true;
	for (const asSSemanticSourceInput& Source : Sources)
	{
		if (Source.LogicalSourceKey.IsEmpty() || LogicalSourceKeys.Contains(Source.LogicalSourceKey))
		{
			bCollected = false;
			continue;
		}
		LogicalSourceKeys.Add(Source.LogicalSourceKey);
		asSDirectiveProcessResult Processed = Preprocessor.Process(Source.RawTokens);
		TSharedPtr<asSDirectiveProcessResult> Retained = MakeShared<asSDirectiveProcessResult>(MoveTemp(Processed));
		Result.PreprocessingResults.Add(Retained);
		if (!Retained->IsValid()
			|| !Result.SemanticSession->CollectSource(Preprocessor, *Retained, Source.LogicalSourceKey))
		{
			bCollected = false;
		}
	}
	Result.State = EAngelscriptPreprocessResultState::Parsed;
	if (!bCollected) return Fail({});
	if (!Result.SemanticSession->CloseDeclarationBarrier()) return Fail(TEXT("declaration-barrier-failed"));
	if (!Result.SemanticSession->ResolveDeclarations(WorkerCount))
	{
		return Fail(Result.SemanticSession->SerializeStableDiagnostics());
	}

	FAngelscriptDescriptorConsumer DescriptorConsumer;
	if (!DescriptorConsumer.Project(*Result.SemanticSession, SourceManager, Result))
	{
		return Fail(TEXT("descriptor-projection-failed"));
	}
	if (!BuildDeclarationDependencyGraph(*Result.SemanticSession, SourceManager, Result.DeclarationDependencies))
	{
		return Fail(TEXT("declaration-dependency-finalization-failed"));
	}
	if (!Result.BodyInvalidation.Finalize()) return Fail(TEXT("body-invalidation-finalization-failed"));

	Result.State = EAngelscriptPreprocessResultState::Resolved;
	CollectDiagnostics();
	return Result;
}

END_AS_NAMESPACE
