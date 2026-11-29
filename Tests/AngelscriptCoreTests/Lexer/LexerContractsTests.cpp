#include "TestHarness.h"
#include "TokenizerTestSupport.h"

#include "frontend/Basic/as_character_stream.h"
#include "frontend/Basic/as_identifier_table.h"
#include "frontend/Basic/as_source_manager.h"
#include "frontend/Lexer/as_token.h"

#include "Async/ParallelFor.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformTime.h"
#include "Templates/SharedPointer.h"

#include <string>
#include <type_traits>
#include <vector>

class asCScriptEngine;

static_assert(std::is_copy_constructible_v<AS_NAMESPACE_QUALIFIER asSLexOptions>);
static_assert(!std::is_copy_assignable_v<AS_NAMESPACE_QUALIFIER asSLexOptions>);
static_assert(!std::is_constructible_v<AS_NAMESPACE_QUALIFIER asSLexOptions, const asCScriptEngine*>);
static_assert(std::is_trivially_copyable_v<AS_NAMESPACE_QUALIFIER asCToken>);
static_assert(sizeof(AS_NAMESPACE_QUALIFIER asCToken) <= 64);
static_assert(!std::is_constructible_v<AS_NAMESPACE_QUALIFIER asCTokenizer, const asCScriptEngine*>);

using AngelscriptCoreLexerTest::FExpectedLexDiagnostic;
using AngelscriptCoreLexerTest::FExpectedToken;
using AngelscriptCoreLexerTest::FLexExpectation;
using AngelscriptCoreLexerTest::FTokenizerTestHarness;
using AngelscriptCoreLexerTest::MakeOwnedSourceManager;

namespace
{
	struct FMeasurementSource
	{
		std::string Bytes;
		AS_NAMESPACE_QUALIFIER asCSourceFileID FileID;
		AS_NAMESPACE_QUALIFIER asCSourceManager Manager;

		explicit FMeasurementSource(std::string InBytes)
			: Bytes(std::move(InBytes))
			, Manager(MakeOwnedSourceManager(
				TEXTVIEW("/Angelscript/Test/LexerMeasurement.as"),
				Bytes,
				&FileID))
		{
			check(Bytes.size() <= static_cast<size_t>(MAX_int32));
		}
	};

	struct FLexerMeasurement
	{
		bool bSucceeded = false;
		asUINT TokenCount = 0;
		double ElapsedMicroseconds = 0.0;
		FPlatformMemoryStats MemoryBefore;
		FPlatformMemoryStats MemoryAfter;
	};

	FString MakeRepresentativeLexerCorpus()
	{
		FString Corpus;
		constexpr int32 RepeatCount = 256;
		constexpr FStringView Sample =
			TEXTVIEW("namespace Bench { class Sample { UPROPERTY int Count = 42; "
				"void Tick(float Delta) { Count += 1; if (Count > 100) { Count = 0; } } } }\n");
		Corpus.Reserve(Sample.Len() * RepeatCount);
		for (int32 Index = 0; Index < RepeatCount; ++Index)
		{
			Corpus.Append(Sample);
		}
		return Corpus;
	}

	FLexerMeasurement MeasureLexer(
		const FMeasurementSource& Source,
		AS_NAMESPACE_QUALIFIER asCIdentifierTable& IdentifierTable)
	{
		const AS_NAMESPACE_QUALIFIER asCSourceManager Manager(Source.Manager);
		AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine Diagnostics(Manager);
		FLexerMeasurement Result;
		Result.MemoryBefore = FPlatformMemory::GetStats();
		const double StartSeconds = FPlatformTime::Seconds();
		AS_NAMESPACE_QUALIFIER asCTokenizer Tokenizer(
			Manager,
			Manager.MakeRange(Source.FileID, 0, static_cast<asUINT>(Source.Bytes.size())),
			AS_NAMESPACE_QUALIFIER asSLexOptions(),
			IdentifierTable,
			Diagnostics);
		for (size_t Guard = 0; Guard <= Source.Bytes.size(); ++Guard)
		{
			AS_NAMESPACE_QUALIFIER asCToken Token;
			if (!Tokenizer.Lex(Token))
			{
				break;
			}
			if (Token.Kind == AS_NAMESPACE_QUALIFIER asETokenKind::EndOfFile)
			{
				Result.bSucceeded = true;
				break;
			}
			if (Token.Range.Length() == 0)
			{
				break;
			}
			++Result.TokenCount;
		}
		Result.ElapsedMicroseconds = (FPlatformTime::Seconds() - StartSeconds) * 1000000.0;
		Result.MemoryAfter = FPlatformMemory::GetStats();
		return Result;
	}
}

TEST_CASE("AngelscriptCore.Lexer.Contracts.FrozenOptionsAreValueOwned", "[Lexer][Contracts]")
{
	const AS_NAMESPACE_QUALIFIER asSLexOptions Options(
		AS_NAMESPACE_QUALIFIER asEUnicodeIdentifierPolicy::AllowUnicode,
		AS_NAMESPACE_QUALIFIER asETriviaMode::RetainTrivia);
	CHECK(Options.AllowUnicodeIdentifiers());
	CHECK(Options.GetTriviaMode() == AS_NAMESPACE_QUALIFIER asETriviaMode::RetainTrivia);

	FTokenizerTestHarness Text = FTokenizerTestHarness::FromText(TEXTVIEW("class X"));
	CHECK(Text.GetSourceBytes().size() == 7);
	REQUIRE(Text.CheckKinds(
		{
			AS_NAMESPACE_QUALIFIER asETokenKind::KwClass,
			AS_NAMESPACE_QUALIFIER asETokenKind::Identifier,
			AS_NAMESPACE_QUALIFIER asETokenKind::EndOfFile,
		},
		"text input"));

	FTokenizerTestHarness Bytes = FTokenizerTestHarness::FromUtf8Bytes("++");
	CHECK(Bytes.GetSourceBytes().size() == 2);
	REQUIRE(Bytes.CheckKinds(
		{
			AS_NAMESPACE_QUALIFIER asETokenKind::PlusPlus,
			AS_NAMESPACE_QUALIFIER asETokenKind::EndOfFile,
		},
		"byte input"));

	FTokenizerTestHarness Unicode = FTokenizerTestHarness::FromText(TEXTVIEW("\u03c0"));
	{
		const AS_NAMESPACE_QUALIFIER asSLexOptions LocalOptions(
			AS_NAMESPACE_QUALIFIER asEUnicodeIdentifierPolicy::AllowUnicode);
		Unicode.WithOptions(LocalOptions);
	}
	CHECK(Unicode.GetSourceBytes().size() == 2);
	REQUIRE(Unicode.Check(
		FLexExpectation{
			{
				FExpectedToken{
					AS_NAMESPACE_QUALIFIER asETokenKind::Identifier,
					0,
					2,
					AS_NAMESPACE_QUALIFIER asETokenFlags::ContainsUnicode},
				FExpectedToken{AS_NAMESPACE_QUALIFIER asETokenKind::EndOfFile, 2, 2},
			},
			{},
		},
		"block-local options"));
}

TEST_CASE("AngelscriptCore.Lexer.Contracts.CharacterStreamUsesValidatedSnapshotRange", "[Lexer][Contracts]")
{
	FTokenizerTestHarness Owned = FTokenizerTestHarness::FromText(TEXTVIEW("prefix body suffix"));
	const std::string_view Bytes = Owned.GetSourceBytes();
	AS_NAMESPACE_QUALIFIER asCSourceFileID FileID;
	const AS_NAMESPACE_QUALIFIER asCSourceManager Manager = MakeOwnedSourceManager(
		TEXTVIEW("/Angelscript/Test/CharacterStream.as"),
		Bytes,
		&FileID);
	AS_NAMESPACE_QUALIFIER asCCharacterStream Stream;
	REQUIRE(AS_NAMESPACE_QUALIFIER asCCharacterStream::TryCreate(
		Manager,
		Manager.MakeRange(FileID, 7, 11),
		Stream));

	CHECK(Stream.Peek() == static_cast<uint8>('b'));
	CHECK(Stream.GetByteOffset() == 7u);
	CHECK(Stream.Advance(4));
	CHECK(Stream.IsAtEnd());
	CHECK(Stream.GetByteOffset() == 11u);
	CHECK_FALSE(Stream.Advance(1));

	AS_NAMESPACE_QUALIFIER asCCharacterStream Invalid;
	CHECK_FALSE(AS_NAMESPACE_QUALIFIER asCCharacterStream::TryCreate(
		Manager,
		Manager.MakeRange(FileID, 0, 32),
		Invalid));
}

TEST_CASE("AngelscriptCore.Lexer.Contracts.TokenContractIsSourceReferentialAndDeclarative", "[Lexer][Contracts]")
{
	FTokenizerTestHarness Lexer = FTokenizerTestHarness::FromUtf8Bytes("class Name 42 >>");
	const FLexExpectation Expected{
		{
			FExpectedToken{AS_NAMESPACE_QUALIFIER asETokenKind::KwClass, 0, 5},
			FExpectedToken{AS_NAMESPACE_QUALIFIER asETokenKind::Identifier, 6, 10},
			FExpectedToken{AS_NAMESPACE_QUALIFIER asETokenKind::NumericLiteral, 11, 13},
			FExpectedToken{AS_NAMESPACE_QUALIFIER asETokenKind::ShiftRight, 14, 16},
			FExpectedToken{AS_NAMESPACE_QUALIFIER asETokenKind::EndOfFile, 16, 16},
		},
		{},
	};
	REQUIRE(Lexer.Check(Expected, "authored source ranges"));

	constexpr std::string_view Spellings[] = {"class", "Name", "42", ">>"};
	const std::span<const AS_NAMESPACE_QUALIFIER asCToken> Tokens = Lexer.GetTokens();
	for (size_t Index = 0; Index < std::size(Spellings); ++Index)
	{
		const AS_NAMESPACE_QUALIFIER asCToken& Token = Tokens[Index];
		const std::string_view Actual = Lexer.GetSourceBytes().substr(
			Token.Range.Begin.ByteOffset,
			Token.Range.Length());
		CHECK(Actual == Spellings[Index]);
	}
	CHECK(FString(AS_NAMESPACE_QUALIFIER asGetTokenSpelling(Tokens[0].Kind)) == FString(TEXT("class")));
	CHECK(FString(AS_NAMESPACE_QUALIFIER asGetTokenKindName(Tokens[0].Kind)) == FString(TEXT("KwClass")));
	CHECK(AS_NAMESPACE_QUALIFIER asIsKeyword(Tokens[0].Kind));
	CHECK_FALSE(AS_NAMESPACE_QUALIFIER asIsTrivia(Tokens[0].Kind));
	CHECK(EnumHasAnyFlags(Tokens[0].Flags, AS_NAMESPACE_QUALIFIER asETokenFlags::StartOfLine));
	CHECK(Lexer.Describe().find("KwClass") != std::string::npos);
}

TEST_CASE("AngelscriptCore.Lexer.Contracts.PullLexerClassifiesKeywordsReflectionSpellingsLiteralsAndPunctuation", "[Lexer][Contracts]")
{
	FTokenizerTestHarness Lexer = FTokenizerTestHarness::FromText(
		TEXTVIEW("class Thing {\n  UPROPERTY int value = 42;\n  string name = \"AS\"; Thing@ other;\n}"));
	const std::span<const AS_NAMESPACE_QUALIFIER asCToken> Tokens = Lexer.GetTokens();
	REQUIRE(Tokens.size() > 3);
	CHECK(Tokens[0].Kind == AS_NAMESPACE_QUALIFIER asETokenKind::KwClass);
	CHECK(EnumHasAnyFlags(Tokens[0].Flags, AS_NAMESPACE_QUALIFIER asETokenFlags::StartOfLine));
	CHECK(Tokens[1].Kind == AS_NAMESPACE_QUALIFIER asETokenKind::Identifier);
	CHECK(EnumHasAnyFlags(Tokens[1].Flags, AS_NAMESPACE_QUALIFIER asETokenFlags::LeadingSpace));
	CHECK(Tokens[2].Kind == AS_NAMESPACE_QUALIFIER asETokenKind::LeftBrace);

	const AS_NAMESPACE_QUALIFIER asCToken* UProperty = nullptr;
	bool bHasNumericLiteral = false;
	bool bHasStringLiteral = false;
	bool bHasAt = false;
	for (const AS_NAMESPACE_QUALIFIER asCToken& Token : Tokens)
	{
		if (Token.Kind == AS_NAMESPACE_QUALIFIER asETokenKind::KwUProperty)
		{
			UProperty = &Token;
		}
		bHasNumericLiteral |= Token.Kind == AS_NAMESPACE_QUALIFIER asETokenKind::NumericLiteral
			&& Token.Range.Length() == 2;
		bHasStringLiteral |= Token.Kind == AS_NAMESPACE_QUALIFIER asETokenKind::StringLiteral
			&& Token.Range.Length() == 4;
		bHasAt |= Token.Kind == AS_NAMESPACE_QUALIFIER asETokenKind::At;
	}
	REQUIRE(UProperty != nullptr);
	CHECK(AS_NAMESPACE_QUALIFIER asIsKeyword(UProperty->Kind));
	CHECK(bHasNumericLiteral);
	CHECK(bHasStringLiteral);
	CHECK(bHasAt);
}

TEST_CASE("AngelscriptCore.Lexer.Contracts.OnlySixOuterAnnotationsAndCallableIntroducersAreKeywords", "[Lexer][Contracts]")
{
	FTokenizerTestHarness Lexer = FTokenizerTestHarness::FromText(TEXTVIEW(
		"UCLASS USTRUCT UENUM UFUNCTION UPROPERTY UMETA delegate event "
		"Meta Category DisplayName UDELEGATE asset of import from"));
	const std::span<const AS_NAMESPACE_QUALIFIER asCToken> Tokens = Lexer.GetTokens();
	const AS_NAMESPACE_QUALIFIER asETokenKind Expected[] = {
		AS_NAMESPACE_QUALIFIER asETokenKind::KwUClass,
		AS_NAMESPACE_QUALIFIER asETokenKind::KwUStruct,
		AS_NAMESPACE_QUALIFIER asETokenKind::KwUEnum,
		AS_NAMESPACE_QUALIFIER asETokenKind::KwUFunction,
		AS_NAMESPACE_QUALIFIER asETokenKind::KwUProperty,
		AS_NAMESPACE_QUALIFIER asETokenKind::KwUMeta,
		AS_NAMESPACE_QUALIFIER asETokenKind::KwDelegate,
		AS_NAMESPACE_QUALIFIER asETokenKind::KwEvent,
	};
	REQUIRE(Tokens.size() == 17);
	for (size_t Index = 0; Index < std::size(Expected); ++Index)
	{
		CHECK(Tokens[Index].Kind == Expected[Index]);
		CHECK(AS_NAMESPACE_QUALIFIER asIsKeyword(Tokens[Index].Kind));
	}
	for (size_t Index = 8; Index + 1 < Tokens.size(); ++Index)
	{
		CHECK(Tokens[Index].Kind == AS_NAMESPACE_QUALIFIER asETokenKind::Identifier);
		REQUIRE(Tokens[Index].Identifier != nullptr);
		CHECK(Tokens[Index].Identifier->GetReflectionKind() == AS_NAMESPACE_QUALIFIER asEReflectionSpelling::None);
	}
}

TEST_CASE("AngelscriptCore.Lexer.Contracts.LeadingDotExponentAndRadixNumbersRetainWholeTokens", "[Lexer][Contracts]")
{
	FTokenizerTestHarness Lexer = FTokenizerTestHarness::FromText(
		TEXTVIEW(".5 1. 1e+2f 0x2A 0b101 0o52 0d42 123abc 0b102 1e+"));
	const std::span<const AS_NAMESPACE_QUALIFIER asCToken> Tokens = Lexer.GetTokens();
	const asUINT Lengths[] = {2, 2, 5, 4, 5, 4, 4, 6, 5, 3};
	REQUIRE(Tokens.size() == 11);
	for (size_t Index = 0; Index < std::size(Lengths); ++Index)
	{
		CHECK(Tokens[Index].Kind == AS_NAMESPACE_QUALIFIER asETokenKind::NumericLiteral);
		CHECK(Tokens[Index].Range.Length() == Lengths[Index]);
	}
}

TEST_CASE("AngelscriptCore.Lexer.Contracts.HexadecimalEDigitDoesNotAbsorbAdjacentAddition", "[Lexer][Contracts]")
{
	FTokenizerTestHarness Lexer = FTokenizerTestHarness::FromText(TEXTVIEW("0x1e+2 . Member"));
	const std::span<const AS_NAMESPACE_QUALIFIER asCToken> Tokens = Lexer.GetTokens();
	REQUIRE(Tokens.size() == 6);
	CHECK(Tokens[0].Kind == AS_NAMESPACE_QUALIFIER asETokenKind::NumericLiteral);
	CHECK(Tokens[0].Range.Length() == asUINT(4));
	CHECK(Tokens[1].Kind == AS_NAMESPACE_QUALIFIER asETokenKind::Plus);
	CHECK(Tokens[2].Kind == AS_NAMESPACE_QUALIFIER asETokenKind::NumericLiteral);
	CHECK(Tokens[3].Kind == AS_NAMESPACE_QUALIFIER asETokenKind::Dot);
	CHECK(Tokens[4].Kind == AS_NAMESPACE_QUALIFIER asETokenKind::Identifier);
}

TEST_CASE("AngelscriptCore.Lexer.Contracts.RepeatedIdentifiersReuseOneSessionEntry", "[Lexer][Contracts]")
{
	FTokenizerTestHarness Lexer = FTokenizerTestHarness::FromText(TEXTVIEW("Thing Thing Thing"));
	const std::span<const AS_NAMESPACE_QUALIFIER asCToken> Tokens = Lexer.GetTokens();
	REQUIRE(Tokens.size() == 4);
	REQUIRE(Tokens[0].Identifier != nullptr);
	CHECK(Tokens[0].Identifier == Tokens[1].Identifier);
	CHECK(Tokens[1].Identifier == Tokens[2].Identifier);
}

TEST_CASE("AngelscriptCore.Lexer.Contracts.HeredocIsOneLiteralAcrossNewlinesAndEmbeddedQuotes", "[Lexer][Contracts]")
{
	constexpr FStringView Literal = TEXTVIEW("\"\"\"line\n\"quoted\" \\n\"\"\"");
	FString Source(Literal);
	Source += TEXT("; After");
	FTokenizerTestHarness Lexer = FTokenizerTestHarness::FromText(Source);
	const std::span<const AS_NAMESPACE_QUALIFIER asCToken> Tokens = Lexer.GetTokens();
	REQUIRE(Tokens.size() == 4);
	CHECK(Tokens[0].Kind == AS_NAMESPACE_QUALIFIER asETokenKind::StringLiteral);
	CHECK(Tokens[0].Range.Length() == static_cast<asUINT>(Literal.Len()));
	CHECK(Tokens[1].Kind == AS_NAMESPACE_QUALIFIER asETokenKind::Semicolon);
	CHECK(Tokens[2].Kind == AS_NAMESPACE_QUALIFIER asETokenKind::Identifier);
}

TEST_CASE("AngelscriptCore.Lexer.Contracts.PostfixAndNestedGenericPunctuationPreserveMaximalMunch", "[Lexer][Contracts]")
{
	FTokenizerTestHarness Lexer = FTokenizerTestHarness::FromText(
		TEXTVIEW("Value.Member(Arg: 2)[0]++ array<array<int>>"));
	const std::span<const AS_NAMESPACE_QUALIFIER asCToken> Tokens = Lexer.GetTokens();
	REQUIRE(Tokens.size() > 18);
	CHECK(Tokens[1].Kind == AS_NAMESPACE_QUALIFIER asETokenKind::Dot);
	CHECK(Tokens[5].Kind == AS_NAMESPACE_QUALIFIER asETokenKind::Colon);
	CHECK(Tokens[11].Kind == AS_NAMESPACE_QUALIFIER asETokenKind::PlusPlus);
	CHECK(Tokens[17].Kind == AS_NAMESPACE_QUALIFIER asETokenKind::ShiftRight);
	CHECK(Tokens[17].Range.Length() == asUINT(2));
}

TEST_CASE("AngelscriptCore.Lexer.Contracts.IndependentSessionsProduceIdenticalTokenProjection", "[Lexer][Contracts]")
{
	constexpr FStringView Source = TEXTVIEW("namespace Demo { int Count = 0x2A; Count += 1; }");
	FTokenizerTestHarness First = FTokenizerTestHarness::FromText(Source);
	FTokenizerTestHarness Second = FTokenizerTestHarness::FromText(Source);
	const std::string FirstProjection = First.Describe();
	const std::string SecondProjection = Second.Describe();
	CHECK(FirstProjection == SecondProjection);
	CHECK(FirstProjection.find("Whitespace") == std::string::npos);
}

TEST_CASE("AngelscriptCore.Lexer.Contracts.UnicodePolicyIsFrozenPerTokenizer", "[Lexer][Contracts]")
{
	FTokenizerTestHarness Unicode = FTokenizerTestHarness::FromText(TEXTVIEW("\u03c0Value"));
	Unicode.WithOptions(AS_NAMESPACE_QUALIFIER asSLexOptions(
		AS_NAMESPACE_QUALIFIER asEUnicodeIdentifierPolicy::AllowUnicode));
	REQUIRE(Unicode.Check(
		FLexExpectation{
			{
				FExpectedToken{
					AS_NAMESPACE_QUALIFIER asETokenKind::Identifier,
					0,
					7,
					AS_NAMESPACE_QUALIFIER asETokenFlags::ContainsUnicode},
				FExpectedToken{AS_NAMESPACE_QUALIFIER asETokenKind::EndOfFile, 7, 7},
			},
			{},
		},
		"allow Unicode"));

	FTokenizerTestHarness Ascii = FTokenizerTestHarness::FromText(TEXTVIEW("\u03c0Value"));
	REQUIRE(Ascii.Check(
		FLexExpectation{
			{
				FExpectedToken{AS_NAMESPACE_QUALIFIER asETokenKind::Invalid, 0, 2},
				FExpectedToken{AS_NAMESPACE_QUALIFIER asETokenKind::Identifier, 2, 7},
				FExpectedToken{AS_NAMESPACE_QUALIFIER asETokenKind::EndOfFile, 7, 7},
			},
			{
				FExpectedLexDiagnostic{
					AS_NAMESPACE_QUALIFIER asELexDiagnosticID::UnicodeIdentifierDisallowed,
					0,
					2},
			},
		},
		"ASCII-only Unicode"));
}

TEST_CASE("AngelscriptCore.Lexer.Contracts.MalformedBytesAlwaysAdvanceAndDiagnoseOnce", "[Lexer][Contracts]")
{
	const std::string Bytes("\xFF\x00$\"x", 5);
	FTokenizerTestHarness Lexer = FTokenizerTestHarness::FromUtf8Bytes(Bytes);
	REQUIRE(Lexer.Check(
		FLexExpectation{
			{
				FExpectedToken{AS_NAMESPACE_QUALIFIER asETokenKind::Invalid, 0, 1},
				FExpectedToken{AS_NAMESPACE_QUALIFIER asETokenKind::Invalid, 1, 2},
				FExpectedToken{AS_NAMESPACE_QUALIFIER asETokenKind::Invalid, 2, 3},
				FExpectedToken{
					AS_NAMESPACE_QUALIFIER asETokenKind::StringLiteral,
					3,
					5,
					AS_NAMESPACE_QUALIFIER asETokenFlags::Unterminated},
				FExpectedToken{AS_NAMESPACE_QUALIFIER asETokenKind::EndOfFile, 5, 5},
			},
			{
				{AS_NAMESPACE_QUALIFIER asELexDiagnosticID::InvalidUtf8, 0, 1},
				{AS_NAMESPACE_QUALIFIER asELexDiagnosticID::EmbeddedNul, 1, 2},
				{AS_NAMESPACE_QUALIFIER asELexDiagnosticID::UnexpectedCharacter, 2, 3},
				{AS_NAMESPACE_QUALIFIER asELexDiagnosticID::UnterminatedString, 3, 5},
			},
		},
		"mixed malformed bytes"));

	const AS_NAMESPACE_QUALIFIER asCToken& RepeatedEOF = Lexer.GetRepeatedEndOfFile();
	CHECK(RepeatedEOF.Kind == AS_NAMESPACE_QUALIFIER asETokenKind::EndOfFile);
	CHECK(RepeatedEOF.Range.Begin.ByteOffset == 5u);
	CHECK(RepeatedEOF.Range.Length() == 0u);
}

TEST_CASE("AngelscriptCore.Lexer.Contracts.UnterminatedBlockCommentConsumesToEnd", "[Lexer][Contracts]")
{
	constexpr std::string_view Source = "/* unfinished";
	FTokenizerTestHarness Lexer = FTokenizerTestHarness::FromUtf8Bytes(Source);
	Lexer.WithOptions(AS_NAMESPACE_QUALIFIER asSLexOptions(
		AS_NAMESPACE_QUALIFIER asEUnicodeIdentifierPolicy::AsciiOnly,
		AS_NAMESPACE_QUALIFIER asETriviaMode::RetainTrivia));
	REQUIRE(Lexer.Check(
		FLexExpectation{
			{
				FExpectedToken{
					AS_NAMESPACE_QUALIFIER asETokenKind::BlockComment,
					0,
					static_cast<asUINT>(Source.size()),
					AS_NAMESPACE_QUALIFIER asETokenFlags::Unterminated},
				FExpectedToken{
					AS_NAMESPACE_QUALIFIER asETokenKind::EndOfFile,
					static_cast<asUINT>(Source.size()),
					static_cast<asUINT>(Source.size())},
			},
			{
				{AS_NAMESPACE_QUALIFIER asELexDiagnosticID::UnterminatedBlockComment,
					0,
					static_cast<asUINT>(Source.size())},
			},
		},
		"unterminated block comment"));
}

TEST_CASE("AngelscriptCore.Lexer.Contracts.TriviaModesPreserveNonTriviaRanges", "[Lexer][Contracts]")
{
	constexpr FStringView Source = TEXTVIEW(" \n// note\n# value");
	FTokenizerTestHarness Skipped = FTokenizerTestHarness::FromText(Source);
	FTokenizerTestHarness Retained = FTokenizerTestHarness::FromText(Source);
	Retained.WithOptions(AS_NAMESPACE_QUALIFIER asSLexOptions(
		AS_NAMESPACE_QUALIFIER asEUnicodeIdentifierPolicy::AsciiOnly,
		AS_NAMESPACE_QUALIFIER asETriviaMode::RetainTrivia));
	FTokenizerTestHarness Raw = FTokenizerTestHarness::FromText(Source);
	Raw.WithOptions(AS_NAMESPACE_QUALIFIER asSLexOptions(
		AS_NAMESPACE_QUALIFIER asEUnicodeIdentifierPolicy::AsciiOnly,
		AS_NAMESPACE_QUALIFIER asETriviaMode::RawDirective));

	const std::span<const AS_NAMESPACE_QUALIFIER asCToken> SkippedTokens = Skipped.GetTokens();
	const std::span<const AS_NAMESPACE_QUALIFIER asCToken> RetainedTokens = Retained.GetTokens();
	const std::span<const AS_NAMESPACE_QUALIFIER asCToken> RawTokens = Raw.GetTokens();
	bool bSkippedHasTrivia = false;
	bool bRetainedHasLineComment = false;
	for (const AS_NAMESPACE_QUALIFIER asCToken& Token : SkippedTokens)
	{
		bSkippedHasTrivia |= AS_NAMESPACE_QUALIFIER asIsTrivia(Token.Kind);
	}
	for (const AS_NAMESPACE_QUALIFIER asCToken& Token : RetainedTokens)
	{
		bRetainedHasLineComment |= Token.Kind == AS_NAMESPACE_QUALIFIER asETokenKind::LineComment;
	}
	CHECK_FALSE(bSkippedHasTrivia);
	CHECK(bRetainedHasLineComment);
	CHECK(RetainedTokens.size() == RawTokens.size());
	CHECK(SkippedTokens[0].Kind == AS_NAMESPACE_QUALIFIER asETokenKind::Hash);
	CHECK(SkippedTokens[0].Range.Begin.FileID.Value == RetainedTokens[3].Range.Begin.FileID.Value);
	CHECK(SkippedTokens[0].Range.Begin.ByteOffset == RetainedTokens[3].Range.Begin.ByteOffset);
	CHECK(SkippedTokens[0].Range.End.ByteOffset == RetainedTokens[3].Range.End.ByteOffset);
}

TEST_CASE("AngelscriptCore.Lexer.Contracts.IndependentParallelSessionsRemainDeterministic", "[Lexer][Contracts]")
{
	constexpr FStringView Source = TEXTVIEW("class Parallel { UFUNCTION void Run(int Value); }");
	std::vector<std::string> Projections(16);
	ParallelFor(static_cast<int32>(Projections.size()), [&Projections, Source](int32 Index)
	{
		FTokenizerTestHarness Lexer = FTokenizerTestHarness::FromText(Source);
		Lexer.WithOptions(AS_NAMESPACE_QUALIFIER asSLexOptions(
			AS_NAMESPACE_QUALIFIER asEUnicodeIdentifierPolicy::AllowUnicode));
		Projections[Index] = Lexer.Describe();
	});
	for (size_t Index = 1; Index < Projections.size(); ++Index)
	{
		CHECK(Projections[0] == Projections[Index]);
	}
}

TEST_CASE("AngelscriptCore.Lexer.Contracts.RepresentativeCorpusRecordsColdAndWarmEvidence", "[Lexer][Contracts]")
{
	const FString Corpus = MakeRepresentativeLexerCorpus();
	FTokenizerTestHarness Encoded = FTokenizerTestHarness::FromText(Corpus);
	const FMeasurementSource Source(std::string(Encoded.GetSourceBytes()));
	AS_NAMESPACE_QUALIFIER asCIdentifierTable IdentifierTable;

	const asUINT AllocationsBeforeCold = IdentifierTable.GetUniqueEntryAllocationCount();
	const FLexerMeasurement Cold = MeasureLexer(Source, IdentifierTable);
	const asUINT AllocationsAfterCold = IdentifierTable.GetUniqueEntryAllocationCount();
	const asUINT AllocationsBeforeWarm = AllocationsAfterCold;
	const FLexerMeasurement Warm = MeasureLexer(Source, IdentifierTable);
	const asUINT AllocationsAfterWarm = IdentifierTable.GetUniqueEntryAllocationCount();

	CHECK(Cold.bSucceeded);
	CHECK(Warm.bSucceeded);
	CHECK(Cold.TokenCount > 0);
	CHECK(Cold.TokenCount == Warm.TokenCount);
	CHECK(AllocationsAfterCold > AllocationsBeforeCold);
	CHECK(AllocationsAfterCold < Cold.TokenCount);
	CHECK(AllocationsBeforeWarm == AllocationsAfterWarm);
}

TEST_CASE("AngelscriptCore.Lexer.Contracts.EmptyAndTriviaOnlySourcesReachStableEOF", "[Lexer][Contracts]")
{
	FTokenizerTestHarness Empty = FTokenizerTestHarness::FromUtf8Bytes({});
	REQUIRE(Empty.Check(
		FLexExpectation{
			{
				FExpectedToken{
					AS_NAMESPACE_QUALIFIER asETokenKind::EndOfFile,
					0,
					0,
					AS_NAMESPACE_QUALIFIER asETokenFlags::StartOfLine},
			},
			{},
		},
		"empty source"));

	FTokenizerTestHarness Trivia = FTokenizerTestHarness::FromUtf8Bytes(" \t\r\n");
	REQUIRE(Trivia.Check(
		FLexExpectation{
			{
				FExpectedToken{
					AS_NAMESPACE_QUALIFIER asETokenKind::EndOfFile,
					4,
					4,
					AS_NAMESPACE_QUALIFIER asETokenFlags::StartOfLine
						| AS_NAMESPACE_QUALIFIER asETokenFlags::LeadingSpace},
			},
			{},
		},
		"trivia-only source"));
}
