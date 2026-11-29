#include "TestHarness.h"
#include "NativeEngineTestSupport.h"
#include "as_builder.h"
#include "frontend/AST/as_decl.h"
#include "frontend/Lexer/as_tokenizer.h"
#include "Math/NumericLimits.h"

namespace
{
	static AS_NAMESPACE_QUALIFIER asSBuilderOptions MakeOptions(const TCHAR* Scope = TEXT("builder.source-entry"), int32 Workers = 1)
	{
		AS_NAMESPACE_QUALIFIER asSBuilderOptions Options;
		Options.StableScope = Scope;
		Options.WorkerCount = Workers;
		return Options;
	}

	static bool SliceEquals(TConstArrayView<uint8> Bytes, const ANSICHAR* Expected, int32 ExpectedLen)
	{
		return Bytes.Num() == ExpectedLen
			&& FMemory::Memcmp(Bytes.GetData(), Expected, ExpectedLen) == 0;
	}

	static bool AdmissionFailed(const AS_NAMESPACE_QUALIFIER asCBuilder& Builder)
	{
		const auto* Result = Builder.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage::SourceReady);
		return Result != nullptr && !Result->Succeeded && !Result->Error.IsEmpty();
	}
}

TEST_CASE("AngelscriptCore.Compile.BuilderSourceEntry.SharedBodyThroughFrontend", "[Compile][BuilderSourceEntry]")
{
	FUtf8String Body = AngelscriptNativeEngineTest::MakeUtf8FromText(TEXT("class Unit {}"));
	const UTF8CHAR* const Allocated = *Body;
	const TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe> Source =
		MakeShared<FAngelscriptSource, ESPMode::ThreadSafe>(FString(TEXT("A.as")), MoveTemp(Body));
	TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources;
	Sources.Add(Source);
	AS_NAMESPACE_QUALIFIER asCBuilder Builder(Sources, MakeOptions());
	Sources.Reset();

	CHECK(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsResolved));
	const AS_NAMESPACE_QUALIFIER asCSourceManager* Manager = Builder.GetSourceManager();
	REQUIRE((Manager) != nullptr);

	const AS_NAMESPACE_QUALIFIER asCSourceRange UnitRange = Manager->MakeRange(
		AS_NAMESPACE_QUALIFIER asCSourceFileID(1), 6, 10);
	TConstArrayView<uint8> Slice;
	CHECK(Manager->TryGetBytes(UnitRange, Slice));
	CHECK(SliceEquals(Slice, "Unit", 4));
	CHECK(Slice.GetData() == reinterpret_cast<const uint8*>(Allocated) + 6);

	bool bFoundToken = false;
	for (const auto& Input : Builder.GetLexedSources())
	{
		for (const AS_NAMESPACE_QUALIFIER asCToken& Token : Input.RawTokens)
		{
			TConstArrayView<uint8> TokenBytes;
			if (!Manager->TryGetBytes(Token.Range, TokenBytes) || !SliceEquals(TokenBytes, "Unit", 4))
			{
				continue;
			}
			CHECK(TokenBytes.GetData() == reinterpret_cast<const uint8*>(Allocated) + 6);
			bFoundToken = true;
		}
	}
	CHECK(bFoundToken);
}

TEST_CASE("AngelscriptCore.Compile.BuilderSourceEntry.SeparateInputIdentitySameSource", "[Compile][BuilderSourceEntry]")
{
	const TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe> Source =
		AngelscriptNativeEngineTest::MakeSharedSource(TEXT("A.as"), TEXT("class Unit {}"));
	TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> FirstSources;
	TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> SecondSources;
	FirstSources.Add(Source);
	SecondSources.Add(Source);
	AS_NAMESPACE_QUALIFIER asCBuilder First(FirstSources, MakeOptions(TEXT("builder.first")));
	AS_NAMESPACE_QUALIFIER asCBuilder Second(SecondSources, MakeOptions(TEXT("builder.second")));
	FirstSources.Reset();
	SecondSources.Reset();

	CHECK(First.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsResolved));
	CHECK(Second.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsResolved));
	const AS_NAMESPACE_QUALIFIER asCSourceManager* FirstManager = First.GetSourceManager();
	const AS_NAMESPACE_QUALIFIER asCSourceManager* SecondManager = Second.GetSourceManager();
	REQUIRE((FirstManager) != nullptr);
	REQUIRE((SecondManager) != nullptr);
	CHECK(FirstManager->GetSnapshotID() != SecondManager->GetSnapshotID());

	const AS_NAMESPACE_QUALIFIER asCSourceFileID FileID(1);
	const AS_NAMESPACE_QUALIFIER asCSourceRange FirstRange = FirstManager->MakeRange(FileID, 6, 10);
	const AS_NAMESPACE_QUALIFIER asCSourceRange SecondRange = SecondManager->MakeRange(FileID, 6, 10);
	TConstArrayView<uint8> FirstSlice;
	TConstArrayView<uint8> SecondSlice;
	CHECK(FirstManager->TryGetBytes(FirstRange, FirstSlice));
	CHECK(SecondManager->TryGetBytes(SecondRange, SecondSlice));
	CHECK(SliceEquals(FirstSlice, "Unit", 4));
	CHECK(SliceEquals(SecondSlice, "Unit", 4));
	CHECK(FirstSlice.GetData() == SecondSlice.GetData());
	CHECK((FirstRange.Begin.FileID.Value) == (FileID.Value));
	CHECK((SecondRange.Begin.FileID.Value) == (FileID.Value));

	const AS_NAMESPACE_QUALIFIER asCSourceRange Mixed(FirstRange.Begin, SecondRange.End);
	TConstArrayView<uint8> MixedSlice;
	CHECK_FALSE(FirstManager->TryGetBytes(Mixed, MixedSlice));
	CHECK_FALSE(SecondManager->TryGetBytes(Mixed, MixedSlice));
}

TEST_CASE("AngelscriptCore.Compile.BuilderSourceEntry.RawCoordinatesAndDiagnostics", "[Compile][BuilderSourceEntry]")
{
	const uint8 Raw[] = {0xEF, 0xBB, 0xBF, 0x61, 0x0D, 0x0A, 0xC3, 0xA9, 0x00, 0xFF};
	const TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe> Source =
		AngelscriptNativeEngineTest::MakeSharedSourceBytes(TEXT("A.as"), MakeArrayView(Raw));
	TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources;
	Sources.Add(Source);
	AS_NAMESPACE_QUALIFIER asCBuilder Builder(Sources, MakeOptions());
	Sources.Reset();

	Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::Lexed);
	const AS_NAMESPACE_QUALIFIER asCSourceManager* Manager = Builder.GetSourceManager();
	REQUIRE((Manager) != nullptr);

	TConstArrayView<uint8> Body;
	CHECK(Manager->TryGetBytes(
		Manager->MakeRange(AS_NAMESPACE_QUALIFIER asCSourceFileID(1), 0, 10),
		Body));
	REQUIRE((Body.Num()) == (10));
	CHECK(FMemory::Memcmp(Body.GetData(), Raw, 10) == 0);

	TConstArrayView<uint8> Accent;
	CHECK(Manager->TryGetBytes(
		Manager->MakeRange(AS_NAMESPACE_QUALIFIER asCSourceFileID(1), 6, 8),
		Accent));
	const uint8 ExpectedAccent[] = {0xC3, 0xA9};
	REQUIRE((Accent.Num()) == (2));
	CHECK(FMemory::Memcmp(Accent.GetData(), ExpectedAccent, 2) == 0);

	TConstArrayView<uint8> Nul;
	CHECK(Manager->TryGetBytes(
		Manager->MakeRange(AS_NAMESPACE_QUALIFIER asCSourceFileID(1), 8, 9),
		Nul));
	REQUIRE((Nul.Num()) == (1));
	CHECK((Nul[0]) == (static_cast<uint8>(0)));

	const auto* Lexed = Builder.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage::Lexed);
	REQUIRE((Lexed) != nullptr);
	bool bSawNul = false;
	bool bSawInvalidUtf8 = false;
	for (const AS_NAMESPACE_QUALIFIER asSDiagnosticRecord& Record : Lexed->Diagnostics)
	{
		if (Record.DiagnosticID == static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asELexDiagnosticID::EmbeddedNul)
			&& Record.PrimaryRange.Begin.ByteOffset == 8)
		{
			bSawNul = true;
		}
		if (Record.DiagnosticID == static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asELexDiagnosticID::InvalidUtf8)
			&& Record.PrimaryRange.Begin.ByteOffset == 9)
		{
			bSawInvalidUtf8 = true;
		}
	}
	CHECK(bSawNul);
	CHECK(bSawInvalidUtf8);
}

TEST_CASE("AngelscriptCore.Compile.BuilderSourceEntry.InputAdmission", "[Compile][BuilderSourceEntry]")
{
	const auto Options = MakeOptions();

	{
		TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Empty;
		AS_NAMESPACE_QUALIFIER asCBuilder Builder(Empty, Options);
		CHECK_FALSE(Builder.RunThrough());
		CHECK(AdmissionFailed(Builder));
	}

	{
		FAngelscriptSource Unprepared;
		Unprepared.AbsoluteFilename = TEXT("C:/DoesNotExist/A.as");
		TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources;
		Sources.Add(MakeShared<FAngelscriptSource, ESPMode::ThreadSafe>(MoveTemp(Unprepared)));
		AS_NAMESPACE_QUALIFIER asCBuilder Builder(Sources, Options);
		CHECK_FALSE(Builder.RunThrough());
		CHECK(AdmissionFailed(Builder));
	}

	{
		TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources;
		Sources.Add(AngelscriptNativeEngineTest::MakeSharedSource(TEXT(""), TEXT("class Unit {}")));
		AS_NAMESPACE_QUALIFIER asCBuilder Builder(Sources, Options);
		CHECK_FALSE(Builder.RunThrough());
		CHECK(AdmissionFailed(Builder));
	}

	{
		TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources;
		Sources.Add(AngelscriptNativeEngineTest::MakeSharedSource(TEXT("A.as"), TEXT("class Unit {}")));
		Sources.Add(AngelscriptNativeEngineTest::MakeSharedSource(TEXT("A.as"), TEXT("class Other {}")));
		AS_NAMESPACE_QUALIFIER asCBuilder Builder(Sources, Options);
		CHECK_FALSE(Builder.RunThrough());
		CHECK(AdmissionFailed(Builder));
	}

	{
		TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources;
		Sources.Add(AngelscriptNativeEngineTest::MakeSharedSource(TEXT("A.as"), TEXT("")));
		Sources.Add(AngelscriptNativeEngineTest::MakeSharedSource(TEXT("a.as"), TEXT("")));
		AS_NAMESPACE_QUALIFIER asCBuilder Builder(Sources, Options);
		CHECK(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::SourceReady));
		CHECK((Builder.GetStage()) == (AS_NAMESPACE_QUALIFIER asEBuilderStage::SourceReady));
	}
}

TEST_CASE("AngelscriptCore.Compile.BuilderSourceEntry.OptionsAndLengthAdmission", "[Compile][BuilderSourceEntry]")
{
	{
		AS_NAMESPACE_QUALIFIER asSBuilderOptions Options = MakeOptions(TEXT(""));
		AS_NAMESPACE_QUALIFIER asCBuilder Builder(
			AngelscriptNativeEngineTest::MakeSourceList(TEXT("A.as"), TEXT("class Unit {}")),
			Options);
		CHECK_FALSE(Builder.RunThrough());
		CHECK(AdmissionFailed(Builder));
	}

	{
		AS_NAMESPACE_QUALIFIER asSBuilderOptions Options = MakeOptions();
		Options.WorkerCount = 0;
		AS_NAMESPACE_QUALIFIER asCBuilder Builder(
			AngelscriptNativeEngineTest::MakeSourceList(TEXT("A.as"), TEXT("class Unit {}")),
			Options);
		CHECK(Builder.RunThrough());
		CHECK_FALSE(AdmissionFailed(Builder));
	}

	asUINT Converted = 42;
	CHECK_FALSE(AS_NAMESPACE_QUALIFIER asTryConvertSourceByteLength(
		static_cast<uint64>(TNumericLimits<asUINT>::Max()) + 1,
		Converted));
	CHECK((Converted) == (static_cast<asUINT>(0)));
}

TEST_CASE("AngelscriptCore.Compile.BuilderSourceEntry.StageProgression", "[Compile][BuilderSourceEntry]")
{
	AS_NAMESPACE_QUALIFIER asCBuilder Builder(
		AngelscriptNativeEngineTest::MakeSourceList(TEXT("A.as"), TEXT("class Unit {}")),
		MakeOptions());
	const uint64 Identity = Builder.GetSourceManager()->GetSnapshotID();

	CHECK(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsResolved));
	CHECK((Builder.GetStage()) == (AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsResolved));
	CHECK(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsResolved));
	CHECK((Builder.GetStage()) == (AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsResolved));
	CHECK(Builder.RunStage(AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed));
	CHECK((Builder.GetStage()) == (AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed));
	CHECK(Builder.RunThrough());
	CHECK((Builder.GetStage()) == (AS_NAMESPACE_QUALIFIER asEBuilderStage::ByteCodeEmitted));
	CHECK((Builder.GetSourceManager()->GetSnapshotID()) == (Identity));

	AS_NAMESPACE_QUALIFIER asCBuilder Skip(
		AngelscriptNativeEngineTest::MakeSourceList(TEXT("A.as"), TEXT("class Unit {}")),
		MakeOptions(TEXT("builder.skip")));
	CHECK(Skip.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::SourceReady));
	CHECK_FALSE(Skip.RunStage(AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed));
	CHECK((Skip.GetStage()) == (AS_NAMESPACE_QUALIFIER asEBuilderStage::SourceReady));
	CHECK_FALSE(Skip.RunStage(AS_NAMESPACE_QUALIFIER asEBuilderStage::SourceReady));
	CHECK((Skip.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed)) == nullptr);
}

TEST_CASE("AngelscriptCore.Compile.BuilderSourceEntry.RetainedAstAndLazyLines", "[Compile][BuilderSourceEntry]")
{
	TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources =
		AngelscriptNativeEngineTest::MakeSourceList(TEXT("A.as"), TEXT("class Unit {}\r\n"));
	TUniquePtr<AS_NAMESPACE_QUALIFIER asCBuilder> Builder =
		MakeUnique<AS_NAMESPACE_QUALIFIER asCBuilder>(Sources, MakeOptions());
	Sources.Reset();
	CHECK(Builder->RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsResolved));

	const AS_NAMESPACE_QUALIFIER asCCompilationSession* Session = Builder->GetCompilationSession();
	REQUIRE((Session) != nullptr);
	const AS_NAMESPACE_QUALIFIER asCTranslationUnitDecl* Root = Session->GetTranslationUnit();
	REQUIRE((Root) != nullptr);
	AS_NAMESPACE_QUALIFIER asCSourceManager Lease = Session->GetASTContext().GetSources();
	const AS_NAMESPACE_QUALIFIER asCSourceRange Range = Root->GetSourceRange();
	AS_NAMESPACE_QUALIFIER asSStableSourceAnchor Anchor;
	CHECK(Lease.TryCreateStableAnchor(Range, Anchor));
	const AS_NAMESPACE_QUALIFIER asCSourceFileID FileID = Range.Begin.FileID;
	CHECK_FALSE(Lease.HasMaterializedLineMap(FileID));

	Builder.Reset();

	TConstArrayView<uint8> Bytes;
	CHECK(Lease.TryGetBytes(Range, Bytes));
	AS_NAMESPACE_QUALIFIER asCSourceRange Relocated;
	CHECK(Lease.TryRelocateStableAnchor(Anchor, Relocated));
	CHECK((Relocated.Begin.ByteOffset) == (Range.Begin.ByteOffset));
	CHECK((Relocated.End.ByteOffset) == (Range.End.ByteOffset));

	AS_NAMESPACE_QUALIFIER asSSourceLineColumn First;
	AS_NAMESPACE_QUALIFIER asSSourceLineColumn Second;
	CHECK(Lease.TryGetLineColumn(Range.Begin, First));
	CHECK(Lease.TryGetLineColumn(Range.Begin, Second));
	CHECK((Second.Line) == (First.Line));
	CHECK((Second.Column) == (First.Column));
	CHECK(Lease.HasMaterializedLineMap(FileID));
}

TEST_CASE("AngelscriptCore.Compile.BuilderSourceEntry.InternalProvenanceStillQueries", "[Compile][BuilderSourceEntry]")
{
	AS_NAMESPACE_QUALIFIER asCBuilder Builder(
		AngelscriptNativeEngineTest::MakeSourceList(TEXT("A.as"), TEXT("class Unit {}")),
		MakeOptions());
	CHECK(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsResolved));
	AS_NAMESPACE_QUALIFIER asCSourceManager Sources = *Builder.GetSourceManager();
	const AS_NAMESPACE_QUALIFIER asCSourceFileID FileID(1);
	const AS_NAMESPACE_QUALIFIER asCSourceRange Direct = Sources.MakeRange(FileID, 0, 13);
	const AS_NAMESPACE_QUALIFIER asCSourceRange Unit = Sources.MakeRange(FileID, 6, 10);

	AS_NAMESPACE_QUALIFIER asSSourceOriginRecord DirectOrigin;
	DirectOrigin.Kind = AS_NAMESPACE_QUALIFIER asESourceOriginKind::Direct;
	DirectOrigin.ProducedRange = Direct;
	DirectOrigin.Producer = TEXT("input");
	const AS_NAMESPACE_QUALIFIER asCSourceOriginID DirectID = Sources.AddOrigin(DirectOrigin);
	CHECK(DirectID.IsValid());

	AS_NAMESPACE_QUALIFIER asSSourceOriginRecord Transformed;
	Transformed.Kind = AS_NAMESPACE_QUALIFIER asESourceOriginKind::Transformed;
	Transformed.ProducedRange = Unit;
	Transformed.ParentRange = Direct;
	Transformed.ParentOrigin = DirectID;
	Transformed.Producer = TEXT("test-transform");
	const AS_NAMESPACE_QUALIFIER asCSourceOriginID TransformedID = Sources.AddOrigin(Transformed);
	CHECK(TransformedID.IsValid());

	const AS_NAMESPACE_QUALIFIER asCTranslationUnitDecl* Root =
		Builder.GetCompilationSession()->GetTranslationUnit();
	REQUIRE((Root) != nullptr);
	TArray<AS_NAMESPACE_QUALIFIER asSSourceOriginRecord> Found;
	CHECK(Sources.FindOrigins(Root->GetSourceRange(), Found));
	CHECK(Found.Num() >= 1);

	TArray<AS_NAMESPACE_QUALIFIER asSSourceOriginRecord> Chain;
	CHECK(Sources.TryResolveOriginChain(TransformedID, Chain));
	REQUIRE((Chain.Num()) == (2));
	TConstArrayView<uint8> Terminal;
	CHECK(Sources.TryGetBytes(Chain.Last().ProducedRange, Terminal));
	CHECK(SliceEquals(Terminal, "class Unit {}", 13));

	AS_NAMESPACE_QUALIFIER asCBuilder Foreign(
		AngelscriptNativeEngineTest::MakeSourceList(TEXT("A.as"), TEXT("class Unit {}")),
		MakeOptions(TEXT("builder.foreign")));
	CHECK(Foreign.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::SourceReady));
	TArray<AS_NAMESPACE_QUALIFIER asSSourceOriginRecord> ForeignChain;
	CHECK_FALSE(Foreign.GetSourceManager()->TryResolveOriginChain(TransformedID, ForeignChain));
}
