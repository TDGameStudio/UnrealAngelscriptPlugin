#include "TestHarness.h"
#include "NativeEngineTestSupport.h"

#include "as_builder.h"
#include "frontend/Compile/as_language_service.h"

namespace
{
	static TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> SourcesFromManager(
		const AS_NAMESPACE_QUALIFIER asCSourceManager& Manager)
	{
		TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources;
		for (asUINT Index = 1; Index <= Manager.GetFileCount(); ++Index)
		{
			const AS_NAMESPACE_QUALIFIER asCSourceFileID File(Index);
			FStringView Key;
			TConstArrayView<uint8> Bytes;
			if (!Manager.TryGetLogicalSourceKey(File, Key) || !Manager.TryGetBytes(File, Bytes))
			{
				continue;
			}
			Sources.Add(AngelscriptNativeEngineTest::MakeSharedSourceBytes(Key, Bytes));
		}
		return Sources;
	}

	static const AS_NAMESPACE_QUALIFIER asSDiagnosticGroup* FindUnresolved(
		TConstArrayView<AS_NAMESPACE_QUALIFIER asSDiagnosticGroup> Groups)
	{
		for (const AS_NAMESPACE_QUALIFIER asSDiagnosticGroup& Group : Groups)
		{
			if (Group.Primary.DiagnosticID
				== static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::UnresolvedReference))
			{
				return &Group;
			}
		}
		return nullptr;
	}
}

TEST_CASE("AngelscriptCore.Diagnostics.LanguageService.RetainedSdkAttachment", "[Diagnostics][LanguageService]")
{
	AS_NAMESPACE_QUALIFIER asSBuilderOptions Options;
	Options.StableScope = TEXT("language-service");
	TSharedPtr<const AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe> Result;
	{
		AS_NAMESPACE_QUALIFIER asCBuilder Builder(
			AngelscriptNativeEngineTest::MakeSourceList(
				TEXT("Typo.as"),
				TEXT("int F(){ int Count=1; return Cout; }")),
			Options);
		CHECK_FALSE(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed));
		TUniquePtr<AS_NAMESPACE_QUALIFIER asCCompileOutput> Output = Builder.TakeCompileOutput();
		REQUIRE((Output.Get()) != nullptr);
		Result = Output->GetDiagnosticResult();
	}
	CHECK(Result.IsValid());
	std::shared_ptr<AS_NAMESPACE_QUALIFIER asCLanguageService> Service =
		AS_NAMESPACE_QUALIFIER asCLanguageService::Create();
	CHECK((static_cast<int32>(Service->AttachCompilation(Result.ToSharedRef()))) == (static_cast<int32>(AS_NAMESPACE_QUALIFIER asELanguageServiceStatus::Succeeded)));
	Result.Reset();
	const TConstArrayView<AS_NAMESPACE_QUALIFIER asSDiagnosticGroup> Groups = Service->GetGroups();
	const AS_NAMESPACE_QUALIFIER asSDiagnosticGroup* Group = FindUnresolved(Groups);
	REQUIRE((Group) != nullptr);
	FString Text;
	CHECK((static_cast<int32>(Service->Format(*Group, Text))) == (static_cast<int32>(AS_NAMESPACE_QUALIFIER asELanguageServiceStatus::Succeeded)));
	CHECK(Text.Contains(TEXT("Cout")));
	CHECK(Text.Contains(TEXT("Count")));
	REQUIRE((Group->Fixes.Num()) == (1));
	TSharedPtr<const AS_NAMESPACE_QUALIFIER asCSourceSnapshot, ESPMode::ThreadSafe> Snapshot;
	CHECK((static_cast<int32>(Service->ApplyFix(Group->Fixes[0], Snapshot))) == (static_cast<int32>(AS_NAMESPACE_QUALIFIER asELanguageServiceStatus::Succeeded)));
	CHECK(Snapshot.IsValid());
	TConstArrayView<uint8> Bytes;
	CHECK(Snapshot->GetManager().TryGetBytes(
		AS_NAMESPACE_QUALIFIER asCSourceFileID(1), Bytes));
	CHECK(Bytes.Num() >= 5);
	bool bHasCount = false;
	for (int32 Index = 0; Index + 4 < Bytes.Num(); ++Index)
	{
		if (Bytes[Index] == 'C' && Bytes[Index + 1] == 'o' && Bytes[Index + 2] == 'u'
			&& Bytes[Index + 3] == 'n' && Bytes[Index + 4] == 't'
			&& (Index + 5 >= Bytes.Num() || Bytes[Index + 5] != 't'))
		{
			bHasCount = true;
		}
	}
	CHECK(bHasCount);
}

TEST_CASE("AngelscriptCore.Diagnostics.LanguageService.FeatureAndOwnerBoundaries", "[Diagnostics][LanguageService]")
{
	std::shared_ptr<AS_NAMESPACE_QUALIFIER asCLanguageService> DiagnosticsOnly =
		AS_NAMESPACE_QUALIFIER asCLanguageService::Create(
			AS_NAMESPACE_QUALIFIER asLANGUAGE_SERVICE_DIAGNOSTICS);
	AS_NAMESPACE_QUALIFIER asSBuilderOptions Options;
	Options.StableScope = TEXT("language-service");
	AS_NAMESPACE_QUALIFIER asCBuilder FirstBuilder(
		AngelscriptNativeEngineTest::MakeSourceList(
			TEXT("Typo.as"),
			TEXT("int F(){ int Count=1; return Cout; }")),
		Options);
	CHECK_FALSE(FirstBuilder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed));
	const TSharedRef<const AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe> First =
		FirstBuilder.GetCompileOutput()->GetDiagnosticResult();
	CHECK((static_cast<int32>(DiagnosticsOnly->AttachCompilation(First))) == (static_cast<int32>(AS_NAMESPACE_QUALIFIER asELanguageServiceStatus::Succeeded)));
	CHECK((static_cast<int32>(DiagnosticsOnly->QueryCompletion())) == (static_cast<int32>(AS_NAMESPACE_QUALIFIER asELanguageServiceStatus::Unavailable)));
	CHECK((static_cast<int32>(DiagnosticsOnly->QueryHover())) == (static_cast<int32>(AS_NAMESPACE_QUALIFIER asELanguageServiceStatus::Unavailable)));
	const AS_NAMESPACE_QUALIFIER asSDiagnosticGroup* Group = FindUnresolved(DiagnosticsOnly->GetGroups());
	REQUIRE((Group) != nullptr);
	FString Text;
	CHECK((static_cast<int32>(DiagnosticsOnly->Format(*Group, Text))) == (static_cast<int32>(AS_NAMESPACE_QUALIFIER asELanguageServiceStatus::Succeeded)));
	TSharedPtr<const AS_NAMESPACE_QUALIFIER asCSourceSnapshot, ESPMode::ThreadSafe> Snapshot;
	CHECK((static_cast<int32>(DiagnosticsOnly->ApplyFix(Group->Fixes[0], Snapshot))) == (static_cast<int32>(AS_NAMESPACE_QUALIFIER asELanguageServiceStatus::Unavailable)));
	CHECK_FALSE(Snapshot.IsValid());

	AS_NAMESPACE_QUALIFIER asSDiagnosticGroup Copied = *Group;
	AS_NAMESPACE_QUALIFIER asCBuilder SecondBuilder(
		AngelscriptNativeEngineTest::MakeSourceList(TEXT("Ok.as"), TEXT("int G(){ return 2; }")),
		Options);
	CHECK(SecondBuilder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed));
	const TSharedRef<const AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe> Second =
		SecondBuilder.GetCompileOutput()->GetDiagnosticResult();
	CHECK((static_cast<int32>(DiagnosticsOnly->AttachCompilation(Second))) == (static_cast<int32>(AS_NAMESPACE_QUALIFIER asELanguageServiceStatus::Succeeded)));
	FString Unchanged = TEXT("keep");
	CHECK((static_cast<int32>(DiagnosticsOnly->Format(Copied, Unchanged))) == (static_cast<int32>(AS_NAMESPACE_QUALIFIER asELanguageServiceStatus::OwnerMismatch)));
	CHECK((Unchanged) == (FString(TEXT("keep"))));

	std::shared_ptr<AS_NAMESPACE_QUALIFIER asCLanguageService> EmptyService =
		AS_NAMESPACE_QUALIFIER asCLanguageService::Create();
	const TSharedRef<const AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe> Empty =
		MakeShared<AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe>();
	CHECK((static_cast<int32>(EmptyService->AttachCompilation(Empty))) == (static_cast<int32>(AS_NAMESPACE_QUALIFIER asELanguageServiceStatus::Succeeded)));
	REQUIRE((EmptyService->GetGroups().Num()) == (0));
	CHECK((static_cast<int32>(AS_NAMESPACE_QUALIFIER asELanguageServiceStatus::Unavailable)) != (static_cast<int32>(EmptyService->AttachCompilation(Empty))));
}

TEST_CASE("AngelscriptCore.Diagnostics.LanguageService.AcceptedLanguageServiceBoundaries", "[Diagnostics][LanguageService]")
{
	AS_NAMESPACE_QUALIFIER asSBuilderOptions Options;
	Options.StableScope = TEXT("language-service");
	AS_NAMESPACE_QUALIFIER asCBuilder Builder(
		AngelscriptNativeEngineTest::MakeSourceList(
			TEXT("Typo.as"),
			TEXT("int F(){ int Count=1; return Cout; }")),
		Options);
	CHECK_FALSE(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed));
	std::shared_ptr<AS_NAMESPACE_QUALIFIER asCLanguageService> Service =
		AS_NAMESPACE_QUALIFIER asCLanguageService::Create();
	const TSharedRef<const AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe> Original =
		Builder.GetCompileOutput()->GetDiagnosticResult();
	CHECK((static_cast<int32>(Service->AttachCompilation(Original))) == (static_cast<int32>(AS_NAMESPACE_QUALIFIER asELanguageServiceStatus::Succeeded)));
	const AS_NAMESPACE_QUALIFIER asSDiagnosticGroup* Group = FindUnresolved(Service->GetGroups());
	REQUIRE((Group) != nullptr);
	FString Text;
	CHECK((static_cast<int32>(Service->Format(*Group, Text))) == (static_cast<int32>(AS_NAMESPACE_QUALIFIER asELanguageServiceStatus::Succeeded)));
	const FString Expected = FString(TEXT(
		"Typo.as:1:30: error: unresolved reference 'Cout'\n"
		"int F(){ int Count=1; return Cout; }\n"
		"                             ^~~~\n"
		"Typo.as:1:10: note: did you mean 'Count'?\n"
		"int F(){ int Count=1; return Cout; }\n"
		"         ^~~~~~~~~~~"));
	CHECK((Text) == (Expected));
	CHECK((Group->Notes[0].Arguments[0].TextValue) == (FString(TEXT("Count"))));
	REQUIRE((Group->Fixes[0].SourceEdits[0].ReplacementUtf8.Num()) == (5));
	CHECK((Group->Fixes[0].SourceEdits[0].ReplacementUtf8[0]) == (static_cast<uint8>('C')));
	TSharedPtr<const AS_NAMESPACE_QUALIFIER asCSourceSnapshot, ESPMode::ThreadSafe> Snapshot;
	CHECK((static_cast<int32>(Service->ApplyFix(Group->Fixes[0], Snapshot))) == (static_cast<int32>(AS_NAMESPACE_QUALIFIER asELanguageServiceStatus::Succeeded)));
	CHECK(FindUnresolved(Original->GetGroups()) != nullptr);
	AS_NAMESPACE_QUALIFIER asSBuilderOptions Again = Options;
	AS_NAMESPACE_QUALIFIER asCBuilder Fixed(SourcesFromManager(Snapshot->GetManager()), Again);
	CHECK(Fixed.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed));
	CHECK((FindUnresolved(Fixed.GetCompileOutput()->GetDiagnosticResult()->GetGroups())) == nullptr);
}
