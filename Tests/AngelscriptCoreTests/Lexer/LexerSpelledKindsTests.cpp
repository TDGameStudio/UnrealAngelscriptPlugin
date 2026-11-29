#include "TestHarness.h"
#include "TokenizerTestSupport.h"

#include "frontend/Lexer/as_token.h"

#include <cstring>
#include <string_view>

using AngelscriptCoreLexerTest::FTokenizerTestHarness;

namespace
{
	constexpr uint64 AcceptedTokenVocabularyFnv1a = 0xa912c3f84387564eull;
}

TEST_CASE("AngelscriptCore.Lexer.SpelledKinds.SpelledKindsRoundTrip", "[Lexer][SpelledKinds]")
{
	asUINT NonEmptyCount = 0;
	for (asUINT Value = 0;
		Value < static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asETokenKind::Count);
		++Value)
	{
		const AS_NAMESPACE_QUALIFIER asETokenKind Kind =
			static_cast<AS_NAMESPACE_QUALIFIER asETokenKind>(Value);
		const ANSICHAR* Spelling = AS_NAMESPACE_QUALIFIER asGetTokenSpellingAnsi(Kind);
		const std::string_view SpellingView(Spelling, std::strlen(Spelling));
		if (SpellingView.empty())
		{
			continue;
		}

		++NonEmptyCount;
		FTokenizerTestHarness Lexer = FTokenizerTestHarness::FromUtf8Bytes(SpellingView);
		REQUIRE(Lexer.CheckKinds(
			{Kind, AS_NAMESPACE_QUALIFIER asETokenKind::EndOfFile},
			SpellingView));

		const std::span<const AS_NAMESPACE_QUALIFIER asCToken> Tokens = Lexer.GetTokens();
		CHECK(Tokens[0].Range.Begin.ByteOffset == 0u);
		CHECK(Tokens[0].Range.End.ByteOffset == static_cast<asUINT>(SpellingView.size()));
		CHECK(Lexer.GetSourceBytes().substr(0, Tokens[0].Range.Length()) == SpellingView);
		CHECK(Lexer.GetDiagnostics().empty());
	}
	CHECK(NonEmptyCount == 107u);
}

TEST_CASE("AngelscriptCore.Lexer.SpelledKinds.AcceptedVocabularyFingerprint", "[Lexer][SpelledKinds]")
{
	constexpr uint64 OffsetBasis = 14695981039346656037ull;
	constexpr uint64 Prime = 1099511628211ull;
	uint64 Fingerprint = OffsetBasis;
	asUINT NonEmptyCount = 0;
	for (asUINT Value = 0;
		Value < static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asETokenKind::Count);
		++Value)
	{
		const uint16 KindValue = static_cast<uint16>(Value);
		Fingerprint ^= static_cast<uint8>(KindValue & 0xffu);
		Fingerprint *= Prime;
		Fingerprint ^= static_cast<uint8>(KindValue >> 8u);
		Fingerprint *= Prime;

		const AS_NAMESPACE_QUALIFIER asETokenKind Kind =
			static_cast<AS_NAMESPACE_QUALIFIER asETokenKind>(Value);
		const ANSICHAR* Spelling = AS_NAMESPACE_QUALIFIER asGetTokenSpellingAnsi(Kind);
		if (Spelling[0] != '\0')
		{
			++NonEmptyCount;
		}
		for (const ANSICHAR* Byte = Spelling; *Byte != '\0'; ++Byte)
		{
			Fingerprint ^= static_cast<uint8>(*Byte);
			Fingerprint *= Prime;
		}
		Fingerprint ^= 0u;
		Fingerprint *= Prime;
	}

	CHECK(static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asETokenKind::Count) == 115u);
	CHECK(NonEmptyCount == 107u);
	CHECK(Fingerprint == AcceptedTokenVocabularyFnv1a);
}

TEST_CASE("AngelscriptCore.Lexer.SpelledKinds.OverlappingSpellingsUseMaximalMunch", "[Lexer][SpelledKinds]")
{
	struct FCase
	{
		std::string_view Source;
		AS_NAMESPACE_QUALIFIER asETokenKind Kind;
	};
	constexpr FCase Cases[] = {
		{">>", AS_NAMESPACE_QUALIFIER asETokenKind::ShiftRight},
		{"**", AS_NAMESPACE_QUALIFIER asETokenKind::Power},
		{">>>", AS_NAMESPACE_QUALIFIER asETokenKind::ShiftRightArithmetic},
		{">>=", AS_NAMESPACE_QUALIFIER asETokenKind::ShiftRightEqual},
		{">>>=", AS_NAMESPACE_QUALIFIER asETokenKind::ShiftRightArithmeticEqual},
		{"**=", AS_NAMESPACE_QUALIFIER asETokenKind::PowerEqual},
	};

	for (const FCase& Case : Cases)
	{
		FTokenizerTestHarness Lexer = FTokenizerTestHarness::FromUtf8Bytes(Case.Source);
		REQUIRE(Lexer.CheckKinds(
			{Case.Kind, AS_NAMESPACE_QUALIFIER asETokenKind::EndOfFile},
			Case.Source));
		const std::span<const AS_NAMESPACE_QUALIFIER asCToken> Tokens = Lexer.GetTokens();
		CHECK(Tokens[0].Range.Begin.ByteOffset == 0u);
		CHECK(Tokens[0].Range.End.ByteOffset == static_cast<asUINT>(Case.Source.size()));
	}
}

TEST_CASE("AngelscriptCore.Lexer.SpelledKinds.KeywordRecognitionIsCaseSensitive", "[Lexer][SpelledKinds]")
{
	FTokenizerTestHarness Lexer = FTokenizerTestHarness::FromUtf8Bytes(
		"class Class CLASS Cast cast UPROPERTY UProperty uproperty");
	const AS_NAMESPACE_QUALIFIER asETokenKind Expected[] = {
		AS_NAMESPACE_QUALIFIER asETokenKind::KwClass,
		AS_NAMESPACE_QUALIFIER asETokenKind::Identifier,
		AS_NAMESPACE_QUALIFIER asETokenKind::Identifier,
		AS_NAMESPACE_QUALIFIER asETokenKind::KwCast,
		AS_NAMESPACE_QUALIFIER asETokenKind::Identifier,
		AS_NAMESPACE_QUALIFIER asETokenKind::KwUProperty,
		AS_NAMESPACE_QUALIFIER asETokenKind::Identifier,
		AS_NAMESPACE_QUALIFIER asETokenKind::Identifier,
		AS_NAMESPACE_QUALIFIER asETokenKind::EndOfFile,
	};
	REQUIRE(Lexer.CheckKinds(Expected, "keyword casing"));

	constexpr std::string_view Spellings[] = {
		"class", "Class", "CLASS", "Cast", "cast", "UPROPERTY", "UProperty", "uproperty"};
	const std::span<const AS_NAMESPACE_QUALIFIER asCToken> Tokens = Lexer.GetTokens();
	for (size_t Index = 0; Index < std::size(Spellings); ++Index)
	{
		CHECK(Lexer.GetSourceBytes().substr(
			Tokens[Index].Range.Begin.ByteOffset,
			Tokens[Index].Range.Length()) == Spellings[Index]);
	}
	CHECK(Lexer.GetDiagnostics().empty());
}

TEST_CASE("AngelscriptCore.Lexer.SpelledKinds.NullKeywordAliasPreservesSpellingAndIdentifierBoundaries", "[Lexer][SpelledKinds]")
{
	FTokenizerTestHarness Lexer = FTokenizerTestHarness::FromUtf8Bytes(
		"null nullptr nullify null0 _null Null");
	REQUIRE(Lexer.CheckKinds({
		AS_NAMESPACE_QUALIFIER asETokenKind::KwNullptr,
		AS_NAMESPACE_QUALIFIER asETokenKind::KwNullptr,
		AS_NAMESPACE_QUALIFIER asETokenKind::Identifier,
		AS_NAMESPACE_QUALIFIER asETokenKind::Identifier,
		AS_NAMESPACE_QUALIFIER asETokenKind::Identifier,
		AS_NAMESPACE_QUALIFIER asETokenKind::Identifier,
		AS_NAMESPACE_QUALIFIER asETokenKind::EndOfFile}, "null aliases and identifier boundaries"));

	constexpr std::string_view Spellings[] = {"null", "nullptr", "nullify", "null0", "_null", "Null"};
	const std::span<const AS_NAMESPACE_QUALIFIER asCToken> Tokens = Lexer.GetTokens();
	for (size_t Index = 0; Index < std::size(Spellings); ++Index)
	{
		CHECK(Lexer.GetSourceBytes().substr(
			Tokens[Index].Range.Begin.ByteOffset, Tokens[Index].Range.Length()) == Spellings[Index]);
	}
	CHECK(Tokens[0].Range.Begin.ByteOffset == 0u);
	CHECK(Tokens[0].Range.End.ByteOffset == 4u);
	CHECK(Tokens[1].Range.Begin.ByteOffset == 5u);
	CHECK(Tokens[1].Range.End.ByteOffset == 12u);
	CHECK(Tokens.back().Range.Begin.ByteOffset == 37u);
	CHECK(std::string_view(AS_NAMESPACE_QUALIFIER asGetTokenSpellingAnsi(
		AS_NAMESPACE_QUALIFIER asETokenKind::KwNullptr)) == "nullptr");
	CHECK(Lexer.GetDiagnostics().empty());
}
