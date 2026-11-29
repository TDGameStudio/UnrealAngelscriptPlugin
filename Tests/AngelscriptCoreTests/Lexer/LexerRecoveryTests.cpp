#include "TestHarness.h"
#include "TokenizerTestSupport.h"

#include "frontend/Lexer/as_token.h"

#include <string>
#include <string_view>
#include <vector>

using AngelscriptCoreLexerTest::FExpectedLexDiagnostic;
using AngelscriptCoreLexerTest::FExpectedToken;
using AngelscriptCoreLexerTest::FLexExpectation;
using AngelscriptCoreLexerTest::FMalformedUtf8Case;
using AngelscriptCoreLexerTest::FTokenizerTestHarness;

namespace
{
	bool SameProjection(
		std::span<const AS_NAMESPACE_QUALIFIER asCToken> Left,
		std::span<const AS_NAMESPACE_QUALIFIER asCToken> Right)
	{
		if (Left.size() != Right.size())
		{
			return false;
		}
		for (size_t Index = 0; Index < Left.size(); ++Index)
		{
			if (Left[Index].Kind != Right[Index].Kind
				|| Left[Index].Range.Begin.ByteOffset != Right[Index].Range.Begin.ByteOffset
				|| Left[Index].Range.End.ByteOffset != Right[Index].Range.End.ByteOffset
				|| Left[Index].Flags != Right[Index].Flags)
			{
				return false;
			}
		}
		return true;
	}
}

TEST_CASE("AngelscriptCore.Lexer.Recovery.MalformedGeneratorIsStableAndIndependent", "[Lexer][Recovery]")
{
	const std::vector<FMalformedUtf8Case> Expected = {
		{"truncated-2-1", std::string("\xC2", 1)},
		{"truncated-3-1", std::string("\xE2", 1)},
		{"truncated-3-2", std::string("\xE2\x82", 2)},
		{"truncated-4-1", std::string("\xF0", 1)},
		{"truncated-4-2", std::string("\xF0\x90", 2)},
		{"truncated-4-3", std::string("\xF0\x90\x80", 3)},
		{"bad-continuation-2", std::string("\xC2\x20", 2)},
		{"bad-continuation-3", std::string("\xE2\x20\xAC", 3)},
		{"bad-continuation-4", std::string("\xF0\x20\x80\x80", 4)},
		{"invalid-continuation-leader", std::string("\x80", 1)},
		{"invalid-leader", std::string("\xFF", 1)},
		{"overlong-2", std::string("\xC0\xAF", 2)},
		{"overlong-3", std::string("\xE0\x80\xAF", 3)},
		{"overlong-4", std::string("\xF0\x80\x80\xAF", 4)},
		{"surrogate", std::string("\xED\xA0\x80", 3)},
		{"above-unicode-max", std::string("\xF4\x90\x80\x80", 4)},
	};
	const std::vector<FMalformedUtf8Case> Actual =
		FTokenizerTestHarness::GenerateMalformedUtf8Cases();
	REQUIRE(Actual.size() == 16);
	REQUIRE(Actual.size() == Expected.size());

	constexpr uint64 OffsetBasis = 14695981039346656037ull;
	constexpr uint64 Prime = 1099511628211ull;
	uint64 Fingerprint = OffsetBasis;
	auto Mix = [&Fingerprint](uint8 Byte)
	{
		Fingerprint ^= Byte;
		Fingerprint *= Prime;
	};
	for (size_t Index = 0; Index < Actual.size(); ++Index)
	{
		CHECK(Actual[Index].Name == Expected[Index].Name);
		CHECK(Actual[Index].Bytes == Expected[Index].Bytes);
		for (size_t Other = 0; Other < Index; ++Other)
		{
			CHECK(Actual[Index].Name != Actual[Other].Name);
			CHECK(Actual[Index].Bytes != Actual[Other].Bytes);
		}
		for (const unsigned char Byte : Actual[Index].Name)
		{
			Mix(Byte);
		}
		Mix(0);
		for (const unsigned char Byte : Actual[Index].Bytes)
		{
			Mix(Byte);
		}
		Mix(0);
	}
	CHECK(Fingerprint == 0x5b75772962a8f9f5ull);
}

TEST_CASE("AngelscriptCore.Lexer.Recovery.MalformedUtf8FamiliesAdvanceExactly", "[Lexer][Recovery]")
{
	const std::vector<FMalformedUtf8Case> Cases =
		FTokenizerTestHarness::GenerateMalformedUtf8Cases();
	for (const FMalformedUtf8Case& Case : Cases)
	{
		FLexExpectation Expected;
		for (size_t Offset = 0; Offset < Case.Bytes.size(); ++Offset)
		{
			if (static_cast<uint8>(Case.Bytes[Offset]) == static_cast<uint8>(' '))
			{
				continue;
			}
			Expected.Tokens.push_back(FExpectedToken{
				AS_NAMESPACE_QUALIFIER asETokenKind::Invalid,
				static_cast<asUINT>(Offset),
				static_cast<asUINT>(Offset + 1),
			});
			Expected.Diagnostics.push_back(FExpectedLexDiagnostic{
				AS_NAMESPACE_QUALIFIER asELexDiagnosticID::InvalidUtf8,
				static_cast<asUINT>(Offset),
				static_cast<asUINT>(Offset + 1),
			});
		}
		Expected.Tokens.push_back(FExpectedToken{
			AS_NAMESPACE_QUALIFIER asETokenKind::EndOfFile,
			static_cast<asUINT>(Case.Bytes.size()),
			static_cast<asUINT>(Case.Bytes.size()),
		});

		FTokenizerTestHarness Lexer = FTokenizerTestHarness::FromUtf8Bytes(Case.Bytes);
		REQUIRE(Lexer.Check(Expected, Case.Name));

		const std::span<const AS_NAMESPACE_QUALIFIER asCToken> Tokens = Lexer.GetTokens();
		const std::span<const AS_NAMESPACE_QUALIFIER asSDiagnosticRecord> Diagnostics =
			Lexer.GetDiagnostics();
		CHECK(Tokens[0].Kind == AS_NAMESPACE_QUALIFIER asETokenKind::Invalid);
		CHECK(Tokens[0].Range.Begin.ByteOffset == 0u);
		CHECK(Tokens[0].Range.End.ByteOffset == 1u);
		CHECK(Diagnostics[0].DiagnosticID == static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asELexDiagnosticID::InvalidUtf8));
		CHECK(Diagnostics[0].PrimaryRange.Begin.ByteOffset == 0u);
		CHECK(Diagnostics[0].PrimaryRange.End.ByteOffset == 1u);
		CHECK(Lexer.GetRepeatedEndOfFile().Range.Begin.ByteOffset == static_cast<asUINT>(Case.Bytes.size()));
	}
}

TEST_CASE("AngelscriptCore.Lexer.Recovery.EmbeddedNulAndUnknownInputStayDistinct", "[Lexer][Recovery]")
{
	const std::string Source("a\x00$b", 4);
	FTokenizerTestHarness Lexer = FTokenizerTestHarness::FromUtf8Bytes(Source);
	REQUIRE(Lexer.Check(
		FLexExpectation{
			{
				{AS_NAMESPACE_QUALIFIER asETokenKind::Identifier, 0, 1},
				{AS_NAMESPACE_QUALIFIER asETokenKind::Invalid, 1, 2},
				{AS_NAMESPACE_QUALIFIER asETokenKind::Invalid, 2, 3},
				{AS_NAMESPACE_QUALIFIER asETokenKind::Identifier, 3, 4},
				{AS_NAMESPACE_QUALIFIER asETokenKind::EndOfFile, 4, 4},
			},
			{
				{AS_NAMESPACE_QUALIFIER asELexDiagnosticID::EmbeddedNul, 1, 2},
				{AS_NAMESPACE_QUALIFIER asELexDiagnosticID::UnexpectedCharacter, 2, 3},
			},
		},
		"embedded NUL versus unknown input"));
}

TEST_CASE("AngelscriptCore.Lexer.Recovery.ValidUnicodeNonIdentifierUsesUnexpectedCharacter", "[Lexer][Recovery]")
{
	const std::string Source("\xC2\xA2", 2);
	FTokenizerTestHarness Lexer = FTokenizerTestHarness::FromUtf8Bytes(Source);
	Lexer.WithOptions(AS_NAMESPACE_QUALIFIER asSLexOptions(
		AS_NAMESPACE_QUALIFIER asEUnicodeIdentifierPolicy::AllowUnicode));
	REQUIRE(Lexer.Check(
		FLexExpectation{
			{
				FExpectedToken{
					AS_NAMESPACE_QUALIFIER asETokenKind::Invalid,
					0,
					2,
					AS_NAMESPACE_QUALIFIER asETokenFlags::StartOfLine
						| AS_NAMESPACE_QUALIFIER asETokenFlags::ContainsUnicode},
				{AS_NAMESPACE_QUALIFIER asETokenKind::EndOfFile, 2, 2},
			},
			{
				{AS_NAMESPACE_QUALIFIER asELexDiagnosticID::UnexpectedCharacter, 0, 2},
			},
		},
		"valid nonidentifier Unicode"));
}

TEST_CASE("AngelscriptCore.Lexer.Recovery.UnicodeContinuationRespectsFrozenPolicy", "[Lexer][Recovery]")
{
	FTokenizerTestHarness Unicode =
		FTokenizerTestHarness::FromText(TEXTVIEW("name\u03c0"));
	Unicode.WithOptions(AS_NAMESPACE_QUALIFIER asSLexOptions(
		AS_NAMESPACE_QUALIFIER asEUnicodeIdentifierPolicy::AllowUnicode));
	REQUIRE(Unicode.Check(
		FLexExpectation{
			{
				FExpectedToken{
					AS_NAMESPACE_QUALIFIER asETokenKind::Identifier,
					0,
					6,
					AS_NAMESPACE_QUALIFIER asETokenFlags::ContainsUnicode},
				{AS_NAMESPACE_QUALIFIER asETokenKind::EndOfFile, 6, 6},
			},
			{},
		},
		"Unicode continuation allowed"));

	FTokenizerTestHarness Ascii =
		FTokenizerTestHarness::FromText(TEXTVIEW("name\u03c0"));
	REQUIRE(Ascii.Check(
		FLexExpectation{
			{
				{AS_NAMESPACE_QUALIFIER asETokenKind::Identifier, 0, 4},
				FExpectedToken{
					AS_NAMESPACE_QUALIFIER asETokenKind::Invalid,
					4,
					6,
					AS_NAMESPACE_QUALIFIER asETokenFlags::ContainsUnicode},
				{AS_NAMESPACE_QUALIFIER asETokenKind::EndOfFile, 6, 6},
			},
			{
				{AS_NAMESPACE_QUALIFIER asELexDiagnosticID::UnicodeIdentifierDisallowed, 4, 6},
			},
		},
		"Unicode continuation disallowed"));
}

TEST_CASE("AngelscriptCore.Lexer.Recovery.QuotedStringsTerminateOrDiagnoseExactly", "[Lexer][Recovery]")
{
	struct FCase
	{
		std::string Name;
		std::string Source;
		bool bTerminated;
	};
	const std::vector<FCase> Cases = {
		{"escaped-double", "\"a\\\"b\"", true},
		{"escaped-single", "'a\\'b'", true},
		{"unterminated-regular", "\"abc", false},
		{"unterminated-triple", "\"\"\"abc", false},
		{"dangling-escape", std::string{'\"', '\\'}, false},
	};
	for (const FCase& Case : Cases)
	{
		FLexExpectation Expected;
		Expected.Tokens.push_back(FExpectedToken{
			AS_NAMESPACE_QUALIFIER asETokenKind::StringLiteral,
			0,
			static_cast<asUINT>(Case.Source.size()),
			Case.bTerminated
				? AS_NAMESPACE_QUALIFIER asETokenFlags::StartOfLine
				: AS_NAMESPACE_QUALIFIER asETokenFlags::StartOfLine
					| AS_NAMESPACE_QUALIFIER asETokenFlags::Unterminated,
			Case.bTerminated
				? AS_NAMESPACE_QUALIFIER asETokenFlags::Unterminated
				: AS_NAMESPACE_QUALIFIER asETokenFlags::None,
		});
		Expected.Tokens.push_back({
			AS_NAMESPACE_QUALIFIER asETokenKind::EndOfFile,
			static_cast<asUINT>(Case.Source.size()),
			static_cast<asUINT>(Case.Source.size()),
		});
		if (!Case.bTerminated)
		{
			Expected.Diagnostics.push_back({
				AS_NAMESPACE_QUALIFIER asELexDiagnosticID::UnterminatedString,
				0,
				static_cast<asUINT>(Case.Source.size()),
			});
		}

		FTokenizerTestHarness Lexer = FTokenizerTestHarness::FromUtf8Bytes(Case.Source);
		REQUIRE(Lexer.Check(Expected, Case.Name));
	}
}

TEST_CASE("AngelscriptCore.Lexer.Recovery.CommentAtBufferEndTerminatesExactly", "[Lexer][Recovery]")
{
	FTokenizerTestHarness Lexer = FTokenizerTestHarness::FromUtf8Bytes("//");
	Lexer.WithOptions(AS_NAMESPACE_QUALIFIER asSLexOptions(
		AS_NAMESPACE_QUALIFIER asEUnicodeIdentifierPolicy::AsciiOnly,
		AS_NAMESPACE_QUALIFIER asETriviaMode::RetainTrivia));
	REQUIRE(Lexer.Check(
		FLexExpectation{
			{
				FExpectedToken{
					AS_NAMESPACE_QUALIFIER asETokenKind::LineComment,
					0,
					2,
					AS_NAMESPACE_QUALIFIER asETokenFlags::StartOfLine,
					AS_NAMESPACE_QUALIFIER asETokenFlags::Unterminated},
				FExpectedToken{
					AS_NAMESPACE_QUALIFIER asETokenKind::EndOfFile,
					2,
					2,
					AS_NAMESPACE_QUALIFIER asETokenFlags::StartOfLine
						| AS_NAMESPACE_QUALIFIER asETokenFlags::LeadingSpace},
			},
			{},
		},
		"line comment at EOF"));
}

TEST_CASE("AngelscriptCore.Lexer.Recovery.TriviaAndCommentTransitionsPreserveFlags", "[Lexer][Recovery]")
{
	constexpr std::string_view Source = "x /*a\r\nb*/ y\r\n//c\r\nz";
	FTokenizerTestHarness Skipped = FTokenizerTestHarness::FromUtf8Bytes(Source);
	REQUIRE(Skipped.CheckKinds(
		{
			AS_NAMESPACE_QUALIFIER asETokenKind::Identifier,
			AS_NAMESPACE_QUALIFIER asETokenKind::Identifier,
			AS_NAMESPACE_QUALIFIER asETokenKind::Identifier,
			AS_NAMESPACE_QUALIFIER asETokenKind::EndOfFile,
		},
		"skip trivia transitions"));

	FTokenizerTestHarness Retained = FTokenizerTestHarness::FromUtf8Bytes(Source);
	Retained.WithOptions(AS_NAMESPACE_QUALIFIER asSLexOptions(
		AS_NAMESPACE_QUALIFIER asEUnicodeIdentifierPolicy::AsciiOnly,
		AS_NAMESPACE_QUALIFIER asETriviaMode::RetainTrivia));
	REQUIRE(Retained.CheckKinds(
		{
			AS_NAMESPACE_QUALIFIER asETokenKind::Identifier,
			AS_NAMESPACE_QUALIFIER asETokenKind::Whitespace,
			AS_NAMESPACE_QUALIFIER asETokenKind::BlockComment,
			AS_NAMESPACE_QUALIFIER asETokenKind::Whitespace,
			AS_NAMESPACE_QUALIFIER asETokenKind::Identifier,
			AS_NAMESPACE_QUALIFIER asETokenKind::Whitespace,
			AS_NAMESPACE_QUALIFIER asETokenKind::LineComment,
			AS_NAMESPACE_QUALIFIER asETokenKind::Whitespace,
			AS_NAMESPACE_QUALIFIER asETokenKind::Identifier,
			AS_NAMESPACE_QUALIFIER asETokenKind::EndOfFile,
		},
		"retain trivia transitions"));

	std::vector<AS_NAMESPACE_QUALIFIER asCToken> RetainedNonTrivia;
	for (const AS_NAMESPACE_QUALIFIER asCToken& Token : Retained.GetTokens())
	{
		if (!AS_NAMESPACE_QUALIFIER asIsTrivia(Token.Kind))
		{
			RetainedNonTrivia.push_back(Token);
		}
		if (Token.Kind == AS_NAMESPACE_QUALIFIER asETokenKind::BlockComment
			|| Token.Kind == AS_NAMESPACE_QUALIFIER asETokenKind::LineComment)
		{
			CHECK_FALSE(EnumHasAnyFlags(
				Token.Flags,
				AS_NAMESPACE_QUALIFIER asETokenFlags::Unterminated));
		}
	}
	CHECK(SameProjection(Skipped.GetTokens(), RetainedNonTrivia));
	CHECK(Retained.GetDiagnostics().empty());
	CHECK(EnumHasAllFlags(
		Skipped.GetTokens()[1].Flags,
		AS_NAMESPACE_QUALIFIER asETokenFlags::StartOfLine
			| AS_NAMESPACE_QUALIFIER asETokenFlags::LeadingSpace));
	CHECK(EnumHasAllFlags(
		Skipped.GetTokens()[2].Flags,
		AS_NAMESPACE_QUALIFIER asETokenFlags::StartOfLine
			| AS_NAMESPACE_QUALIFIER asETokenFlags::LeadingSpace));

	constexpr std::string_view DirectiveSource = "//c\n#x";
	FTokenizerTestHarness DirectiveRetained =
		FTokenizerTestHarness::FromUtf8Bytes(DirectiveSource);
	DirectiveRetained.WithOptions(AS_NAMESPACE_QUALIFIER asSLexOptions(
		AS_NAMESPACE_QUALIFIER asEUnicodeIdentifierPolicy::AsciiOnly,
		AS_NAMESPACE_QUALIFIER asETriviaMode::RetainTrivia));
	FTokenizerTestHarness DirectiveRaw =
		FTokenizerTestHarness::FromUtf8Bytes(DirectiveSource);
	DirectiveRaw.WithOptions(AS_NAMESPACE_QUALIFIER asSLexOptions(
		AS_NAMESPACE_QUALIFIER asEUnicodeIdentifierPolicy::AsciiOnly,
		AS_NAMESPACE_QUALIFIER asETriviaMode::RawDirective));
	const AS_NAMESPACE_QUALIFIER asETokenKind DirectiveKinds[] = {
		AS_NAMESPACE_QUALIFIER asETokenKind::LineComment,
		AS_NAMESPACE_QUALIFIER asETokenKind::Whitespace,
		AS_NAMESPACE_QUALIFIER asETokenKind::Hash,
		AS_NAMESPACE_QUALIFIER asETokenKind::Identifier,
		AS_NAMESPACE_QUALIFIER asETokenKind::EndOfFile,
	};
	REQUIRE(DirectiveRetained.CheckKinds(DirectiveKinds, "retained directive shape"));
	REQUIRE(DirectiveRaw.CheckKinds(DirectiveKinds, "raw directive shape"));
	CHECK(SameProjection(DirectiveRetained.GetTokens(), DirectiveRaw.GetTokens()));
	CHECK(DirectiveRetained.GetDiagnostics().empty());
	CHECK(DirectiveRaw.GetDiagnostics().empty());
}

TEST_CASE("AngelscriptCore.Lexer.Recovery.Utf8BomIsWhitespace", "[Lexer][Recovery]")
{
	const std::string Bom("\xEF\xBB\xBF", 3);
	FTokenizerTestHarness Retained = FTokenizerTestHarness::FromUtf8Bytes(Bom);
	Retained.WithOptions(AS_NAMESPACE_QUALIFIER asSLexOptions(
		AS_NAMESPACE_QUALIFIER asEUnicodeIdentifierPolicy::AsciiOnly,
		AS_NAMESPACE_QUALIFIER asETriviaMode::RetainTrivia));
	REQUIRE(Retained.Check(
		FLexExpectation{
			{
				FExpectedToken{
					AS_NAMESPACE_QUALIFIER asETokenKind::Whitespace,
					0,
					3,
					AS_NAMESPACE_QUALIFIER asETokenFlags::StartOfLine},
				FExpectedToken{
					AS_NAMESPACE_QUALIFIER asETokenKind::EndOfFile,
					3,
					3,
					AS_NAMESPACE_QUALIFIER asETokenFlags::StartOfLine
						| AS_NAMESPACE_QUALIFIER asETokenFlags::LeadingSpace},
			},
			{},
		},
		"UTF-8 BOM retained as whitespace"));

	std::string BomClass = Bom;
	BomClass += "class";
	FTokenizerTestHarness Skipped = FTokenizerTestHarness::FromUtf8Bytes(BomClass);
	REQUIRE(Skipped.Check(
		FLexExpectation{
			{
				FExpectedToken{
					AS_NAMESPACE_QUALIFIER asETokenKind::KwClass,
					3,
					8,
					AS_NAMESPACE_QUALIFIER asETokenFlags::StartOfLine
						| AS_NAMESPACE_QUALIFIER asETokenFlags::LeadingSpace},
				{AS_NAMESPACE_QUALIFIER asETokenKind::EndOfFile, 8, 8},
			},
			{},
		},
		"UTF-8 BOM skipped before keyword"));
}
