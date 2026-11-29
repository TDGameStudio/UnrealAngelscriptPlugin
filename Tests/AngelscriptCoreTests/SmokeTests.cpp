#include "TestHarness.h"
#include "TestCommon/CoreUtilities.h"

#include "Framework/Source/AngelscriptTestSource.h"
#include "frontend/Basic/as_diagnostics.h"
#include "frontend/Basic/as_identifier_table.h"
#include "frontend/Basic/as_source_manager.h"
#include "frontend/Lexer/as_frontend_options.h"
#include "frontend/Lexer/as_tokenizer.h"
#include "unreal/AngelscriptSource.h"

GROUP_BEFORE_GLOBAL(Catch::DefaultGroup)
{
	InitAllThreadPools(true);
}

GROUP_AFTER_GLOBAL(Catch::DefaultGroup)
{
	CleanupAllThreadPools();
}

TEST_CASE("AngelscriptCore.Smoke.TokenizerBasicTokenizesIntDeclaration", "[Smoke][Lexer]")
{
	FUtf8String Body;
	const char* Source = "int Value = 42;";
	Body.AppendChars(reinterpret_cast<const UTF8CHAR*>(Source), static_cast<int32>(FCStringAnsi::Strlen(Source)));

	TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources;
	Sources.Add(MakeShared<FAngelscriptSource, ESPMode::ThreadSafe>(FString(TEXT("/Angelscript/Test/Smoke.as")), MoveTemp(Body)));

	AS_NAMESPACE_QUALIFIER asCSourceManager SourceManager(Sources);
	REQUIRE(SourceManager.IsReady());

	AS_NAMESPACE_QUALIFIER asCIdentifierTable IdentifierTable;
	AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine Diagnostics(SourceManager);
	AS_NAMESPACE_QUALIFIER asCTokenizer Tokenizer(
		SourceManager,
		SourceManager.MakeRange(AS_NAMESPACE_QUALIFIER asCSourceFileID(1), 0, static_cast<asUINT>(FCStringAnsi::Strlen(Source))),
		AS_NAMESPACE_QUALIFIER asSLexOptions(
			AS_NAMESPACE_QUALIFIER asEUnicodeIdentifierPolicy::AsciiOnly,
			AS_NAMESPACE_QUALIFIER asETriviaMode::SkipTrivia),
		IdentifierTable,
		Diagnostics);

	TArray<AS_NAMESPACE_QUALIFIER asETokenKind> Kinds;
	for (;;)
	{
		AS_NAMESPACE_QUALIFIER asCToken Token;
		REQUIRE(Tokenizer.Lex(Token));
		Kinds.Add(Token.Kind);
		if (Token.Kind == AS_NAMESPACE_QUALIFIER asETokenKind::EndOfFile)
		{
			break;
		}
	}

	REQUIRE(Kinds.Num() == 6);
	CHECK(Kinds[0] == AS_NAMESPACE_QUALIFIER asETokenKind::KwInt);
	CHECK(Kinds[1] == AS_NAMESPACE_QUALIFIER asETokenKind::Identifier);
	CHECK(Kinds[2] == AS_NAMESPACE_QUALIFIER asETokenKind::Equal);
	CHECK(Kinds[3] == AS_NAMESPACE_QUALIFIER asETokenKind::NumericLiteral);
	CHECK(Kinds[4] == AS_NAMESPACE_QUALIFIER asETokenKind::Semicolon);
	CHECK(Kinds[5] == AS_NAMESPACE_QUALIFIER asETokenKind::EndOfFile);
}

TEST_CASE("AngelscriptCore.Smoke.TestSourceMacroNormalizesMultilineIndentation", "[Smoke][TestSource]")
{
	const AngelscriptTest::FAngelscriptTestSource Source = AS_TEST_SOURCE(R"AS(
		int Compute(int A, int B)
		{
			return A + B;
		}
	)AS");

	const TConstArrayView<uint8> Bytes = Source.GetBytes();
	REQUIRE(Bytes.Num() > 0);
	const FUTF8ToTCHAR Text(reinterpret_cast<const ANSICHAR*>(Bytes.GetData()), Bytes.Num());
	const FString Normalized(Text.Length(), Text.Get());
	CHECK(Normalized.StartsWith(TEXT("int Compute(int A, int B)\n{")));
	CHECK(Normalized.Contains(TEXT("\treturn A + B;")));
}
