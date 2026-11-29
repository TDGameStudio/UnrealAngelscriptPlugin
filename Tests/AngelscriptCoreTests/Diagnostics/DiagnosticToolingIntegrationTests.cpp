#include "TestHarness.h"
#include "NativeEngineTestSupport.h"
#include "as_definitions.h"
#include "as_objecttype.h"

#include "as_builder.h"
#include "frontend/Basic/as_source_edit.h"
#include "frontend/Compile/as_language_service.h"
#include "frontend/Sema/as_tooling_session.h"

namespace
{
	inline TSharedRef<AS_NAMESPACE_QUALIFIER asSAnalysisInputs, ESPMode::ThreadSafe> MakeInputs(
		TArray<TPair<FString, FString>> Files,
		TSharedPtr<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> Types = nullptr,
		TSharedPtr<asCDefinitions, ESPMode::ThreadSafe> Host = nullptr)
	{
		TSharedRef<AS_NAMESPACE_QUALIFIER asSAnalysisInputs, ESPMode::ThreadSafe> Inputs =
			MakeShared<AS_NAMESPACE_QUALIFIER asSAnalysisInputs, ESPMode::ThreadSafe>();
		for (const TPair<FString, FString>& File : Files)
		{
			Inputs->Sources.Add(AngelscriptNativeEngineTest::MakeSharedSource(File.Key, File.Value));
		}
		Inputs->Options.StableScope = TEXT("tooling");
		if (Types.IsValid())
		{
			Inputs->Options.TypeContext = Types;
		}
		if (Host.IsValid())
		{
			Inputs->OwnedDefinitions.Add(Host);
			Inputs->Options.Dependencies.Add(Host.Get());
		}
		return Inputs;
	}

	inline TSharedPtr<asCDefinitions, ESPMode::ThreadSafe> MakeHostType(
		TSharedRef<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> Types,
		const FString& Name,
		asUINT Arity = 0)
	{
		TUniquePtr<asCDefinitions> Set = MakeUnique<asCDefinitions>();
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Descriptor;
		Descriptor.StableScope = TEXT("tooling-host");
		Descriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Class;
		Descriptor.Name = Name;
		Descriptor.GenericArity = Arity;
		AS_NAMESPACE_QUALIFIER asSStableKey Key;
		asCObjectType* Type = nullptr;
		const auto Narrow = StringCast<ANSICHAR>(*Name);
		if (Set->SetIdentityContext(Types) != asEDefinitionResult::Succeeded
			|| Types->GetIdentityRegistry().InternNominalType(Descriptor, Key)
				!= AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded
			|| Set->CreateObjectType(Key, Narrow.Get(), "", asOBJ_REF | asOBJ_SCRIPT_OBJECT, Type) != asEDefinitionResult::Succeeded
			|| Set->SetTypeDeclarationFacts(*Type, AS_NAMESPACE_QUALIFIER asETypeDeclKind::Class, Arity)
				!= asEDefinitionResult::Succeeded
			|| Set->FinalizeLayouts() != asEDefinitionResult::Succeeded
			|| Set->Freeze() != asEDefinitionResult::Succeeded
			|| !Set->ValidateFrozenDefinitions())
		{
			return nullptr;
		}
		return TSharedPtr<asCDefinitions, ESPMode::ThreadSafe>(Set.Release());
	}

	static const AS_NAMESPACE_QUALIFIER asSDiagnosticGroup* FindId(
		TConstArrayView<AS_NAMESPACE_QUALIFIER asSDiagnosticGroup> Groups,
		asUINT Id)
	{
		for (const AS_NAMESPACE_QUALIFIER asSDiagnosticGroup& Group : Groups)
		{
			if (Group.Primary.DiagnosticID == Id)
			{
				return &Group;
			}
		}
		return nullptr;
	}

	static int32 CountId(
		TConstArrayView<AS_NAMESPACE_QUALIFIER asSDiagnosticGroup> Groups,
		asUINT Id)
	{
		int32 Count = 0;
		for (const AS_NAMESPACE_QUALIFIER asSDiagnosticGroup& Group : Groups)
		{
			if (Group.Primary.DiagnosticID == Id)
			{
				++Count;
			}
		}
		return Count;
	}

	static TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> SourcesFromSnapshot(
		const AS_NAMESPACE_QUALIFIER asCSourceSnapshot& Snapshot)
	{
		TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources;
		const AS_NAMESPACE_QUALIFIER asCSourceManager& Manager = Snapshot.GetManager();
		for (asUINT Index = 1; Index <= Manager.GetFileCount(); ++Index)
		{
			const AS_NAMESPACE_QUALIFIER asCSourceFileID File(Index);
			FStringView Key;
			TConstArrayView<uint8> Bytes;
			if (Manager.TryGetLogicalSourceKey(File, Key) && Manager.TryGetBytes(File, Bytes))
			{
				Sources.Add(AngelscriptNativeEngineTest::MakeSharedSourceBytes(Key, Bytes));
			}
		}
		return Sources;
	}
}

TEST_CASE("AngelscriptCore.Diagnostics.DiagnosticsToolingIntegration.RealCompileFixReanalysis", "[Diagnostics][DiagnosticsToolingIntegration]")
{
	AS_NAMESPACE_QUALIFIER asSBuilderOptions Options;
	Options.StableScope = TEXT("integration.fix");
	AS_NAMESPACE_QUALIFIER asCBuilder Builder(
		AngelscriptNativeEngineTest::MakeSourceList(
			TEXT("Typo.as"),
			TEXT("int F(){ int Count=1; return Cout; }")),
		Options);
	CHECK_FALSE(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed));
	const TSharedRef<const AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe> Original =
		Builder.GetCompileOutput()->GetDiagnosticResult();
	std::shared_ptr<AS_NAMESPACE_QUALIFIER asCLanguageService> Service =
		AS_NAMESPACE_QUALIFIER asCLanguageService::Create();
	CHECK((static_cast<int32>(Service->AttachCompilation(Original))) == (static_cast<int32>(AS_NAMESPACE_QUALIFIER asELanguageServiceStatus::Succeeded)));
	const AS_NAMESPACE_QUALIFIER asSDiagnosticGroup* Group = FindId(
		Service->GetGroups(),
		static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::UnresolvedReference));
	REQUIRE((Group) != nullptr);
	FString Text;
	CHECK((static_cast<int32>(Service->Format(*Group, Text))) == (static_cast<int32>(AS_NAMESPACE_QUALIFIER asELanguageServiceStatus::Succeeded)));
	CHECK(Text.Contains(TEXT("Cout")));
	REQUIRE((Group->Fixes.Num()) == (1));
	TSharedPtr<const AS_NAMESPACE_QUALIFIER asCSourceSnapshot, ESPMode::ThreadSafe> Snapshot;
	CHECK((static_cast<int32>(Service->ApplyFix(Group->Fixes[0], Snapshot))) == (static_cast<int32>(AS_NAMESPACE_QUALIFIER asELanguageServiceStatus::Succeeded)));
	const AS_NAMESPACE_QUALIFIER asSDiagnosticFixAlternative OldFix = Group->Fixes[0];
	CHECK(Snapshot.IsValid());

	AS_NAMESPACE_QUALIFIER asCBuilder FreshBuilder(SourcesFromSnapshot(*Snapshot), Options);
	CHECK(FreshBuilder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed));
	const TSharedRef<const AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe> Fresh =
		FreshBuilder.GetCompileOutput()->GetDiagnosticResult();
	CHECK((CountId(
			Fresh->GetGroups(),
			static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::UnresolvedReference))) == (0));
	REQUIRE((FindId(
		Original->GetGroups(),
		static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::UnresolvedReference))) != nullptr);

	CHECK((static_cast<int32>(Service->AttachCompilation(Fresh))) == (static_cast<int32>(AS_NAMESPACE_QUALIFIER asELanguageServiceStatus::Succeeded)));
	TSharedPtr<const AS_NAMESPACE_QUALIFIER asCSourceSnapshot, ESPMode::ThreadSafe> Rejected;
	CHECK((static_cast<int32>(Service->ApplyFix(OldFix, Rejected))) == (static_cast<int32>(AS_NAMESPACE_QUALIFIER asELanguageServiceStatus::OwnerMismatch)));
	CHECK_FALSE(Rejected.IsValid());
	const AS_NAMESPACE_QUALIFIER asCSourceEditApplier Applier;
	TSharedPtr<const AS_NAMESPACE_QUALIFIER asCSourceSnapshot, ESPMode::ThreadSafe> Stale;
	CHECK_FALSE(Applier.Apply(*Fresh, OldFix, Stale));
}

TEST_CASE("AngelscriptCore.Diagnostics.DiagnosticsToolingIntegration.PartialSourceAndDeterminism", "[Diagnostics][DiagnosticsToolingIntegration]")
{
	const FString Source = TEXT("int F(){ return Missing; } int G(){ int Ready=2; return Ready; }");
	auto AnalyzeWith = [&](int32 Workers, bool bReverse)
	{
		TSharedRef<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> Types =
			MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();
		TSharedPtr<asCDefinitions, ESPMode::ThreadSafe> Host =
			MakeHostType(Types, TEXT("HostValue"));
		TArray<TPair<FString, FString>> Files;
		if (bReverse)
		{
			Files.Add({TEXT("Other.as"), TEXT("int H(){ return 3; }")});
			Files.Add({TEXT("Partial.as"), Source});
		}
		else
		{
			Files.Add({TEXT("Partial.as"), Source});
			Files.Add({TEXT("Other.as"), TEXT("int H(){ return 3; }")});
		}
		TSharedRef<AS_NAMESPACE_QUALIFIER asSAnalysisInputs, ESPMode::ThreadSafe> Inputs =
			MakeInputs(Files, Types, Host);
		Inputs->Options.WorkerCount = Workers;
		Inputs->Options.LexBatchSize = 4;
		AS_NAMESPACE_QUALIFIER asCToolingSession Session(Inputs);
		return Session.Analyze({});
	};

	const AS_NAMESPACE_QUALIFIER asSAnalysisResponse One = AnalyzeWith(1, false);
	const AS_NAMESPACE_QUALIFIER asSAnalysisResponse Four = AnalyzeWith(4, true);
	CHECK((static_cast<int32>(One.Status)) == (static_cast<int32>(AS_NAMESPACE_QUALIFIER asEAnalysisStatus::Partial)));
	CHECK((Four.Status) == (One.Status));
	CHECK((One.Result.IsValid() && Four.Result.IsValid()));
	CHECK_FALSE(One.Result->GetSession()->IsPublishable());
	CHECK((Four.Result->GetSession()->SerializeStableDiagnostics()) == (One.Result->GetSession()->SerializeStableDiagnostics()));

	AS_NAMESPACE_QUALIFIER asSQueryPosition Ready;
	Ready.LogicalSourceKey = TEXT("Partial.as");
	Ready.ByteOffset = static_cast<asUINT>(Source.Find(TEXT("return Ready")) + 7);
	AS_NAMESPACE_QUALIFIER asCToolingSession Query(
		MakeInputs({{TEXT("Partial.as"), Source}}));
	const AS_NAMESPACE_QUALIFIER asSAnalysisResponse ForQuery = Query.Analyze({});
	const AS_NAMESPACE_QUALIFIER asSHoverResult Hover = Query.GetHover(*ForQuery.Result, Ready, {});
	CHECK((static_cast<int32>(Hover.Status)) == (static_cast<int32>(AS_NAMESPACE_QUALIFIER asEAnalysisStatus::Success)));
	CHECK(Hover.Display.Contains(TEXT("Ready")));
	AS_NAMESPACE_QUALIFIER asSQueryPosition CompleteAt;
	CompleteAt.LogicalSourceKey = TEXT("Partial.as");
	CompleteAt.ByteOffset = static_cast<asUINT>(Source.Find(TEXT("int Ready=2; ")) + 13);
	const AS_NAMESPACE_QUALIFIER asSCompletionResult Completion = Query.Complete(CompleteAt, {});
	bool bHasReady = false;
	for (const AS_NAMESPACE_QUALIFIER asSCompletionItem& Item : Completion.Items)
	{
		bHasReady = bHasReady || Item.Name == TEXT("Ready");
	}
	CHECK(bHasReady);
	CHECK((Query.Analyze({}).Result->GetSession()->SerializeStableBodyProjection()) == (ForQuery.Result->GetSession()->SerializeStableBodyProjection()));
}

TEST_CASE("AngelscriptCore.Diagnostics.DiagnosticsToolingIntegration.JoinedEarlyPhaseFailureAndRetainedToolingData", "[Diagnostics][DiagnosticsToolingIntegration]")
{
	const uint8 Unterminated[] = {0x22, 0x61, 0x62, 0x63};
	const int32 Settings[][2] = {{1, 1}, {1, 4}, {4, 1}, {4, 4}};
	FString Canonical;
	for (const int32* Setting : Settings)
	{
		TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources;
		Sources.Add(AngelscriptNativeEngineTest::MakeSharedSourceBytes(
			TEXT("A.as"),
			MakeArrayView(Unterminated)));
		Sources.Add(AngelscriptNativeEngineTest::MakeSharedSource(
			TEXT("B.as"),
			TEXT("int B(){ return 2; }")));
		Sources.Add(AngelscriptNativeEngineTest::MakeSharedSource(
			TEXT("C.as"),
			TEXT("#if defined(\n#endif\n")));
		AS_NAMESPACE_QUALIFIER asSBuilderOptions Options;
		Options.StableScope = TEXT("integration.early");
		Options.WorkerCount = Setting[0];
		Options.LexBatchSize = Setting[1];
		AS_NAMESPACE_QUALIFIER asCBuilder Builder(Sources, Options);
		CHECK_FALSE(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::Preprocessed));
		const TSharedRef<const AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe> Held =
			Builder.CaptureDiagnosticResult();
		const int32 UnterminatedCount = CountId(
			Held->GetGroups(),
			static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::UnterminatedString));
		const int32 MalformedCount = CountId(
			Held->GetGroups(),
			static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::MalformedCondition));
		CHECK(UnterminatedCount >= 1);
		CHECK(MalformedCount >= 1);
		bool bB = false;
		bool bA = false;
		bool bCValid = false;
		const AS_NAMESPACE_QUALIFIER asCSourceManager* Manager = Builder.GetSourceManager();
		REQUIRE((Manager) != nullptr);
		for (const auto& Processed : Builder.GetPreprocessedSources())
		{
			FString Key;
			for (const AS_NAMESPACE_QUALIFIER asCToken& Token : Processed.RawTokens)
			{
				FStringView Found;
				if (Manager->TryGetLogicalSourceKey(Token.Range.Begin.FileID, Found))
				{
					Key = Found;
					break;
				}
			}
			if (Key == TEXT("B.as") && Processed.IsValid())
			{
				bB = true;
			}
			if (Key == TEXT("A.as"))
			{
				bA = true;
			}
			if (Key == TEXT("C.as") && Processed.IsValid())
			{
				bCValid = true;
			}
		}
		CHECK(bB);
		CHECK_FALSE(bA);
		CHECK_FALSE(bCValid);
		if (Builder.GetCompilationSession())
		{
			CHECK_FALSE(Builder.GetCompilationSession()->IsPublishable());
		}
		const int32 AfterFirst = Held->GetGroups().Num();
		CHECK_FALSE(Builder.RunStage(AS_NAMESPACE_QUALIFIER asEBuilderStage::Preprocessed));
		REQUIRE((Builder.CaptureDiagnosticResult()->GetGroups().Num()) == (AfterFirst));
		const FString Fingerprint = FString::Printf(
			TEXT("%d:%d:%d"),
			UnterminatedCount,
			MalformedCount,
			AfterFirst);
		if (Canonical.IsEmpty())
		{
			Canonical = Fingerprint;
		}
		else
		{
			CHECK((Fingerprint) == (Canonical));
		}
		CHECK(Held->GetGroups().Num() > 0);
	}
}
