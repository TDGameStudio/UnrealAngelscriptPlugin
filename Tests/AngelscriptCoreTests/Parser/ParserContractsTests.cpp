#include "TestHarness.h"

#include "Containers/StringConv.h"
#include "NativeEngineTestSupport.h"
#include "frontend/Parser/as_parser.h"

namespace
{
using FSessionRun = AngelscriptNativeEngineTest::FFrontendSessionRun;
}

TEST_CASE("AngelscriptCore.Parser.ParserContracts.GlobalDirectInitializerRemainsDeferredAndKeepsFunctionDeclarations", "[Parser][ParserContracts]")
{
	FSessionRun Run({{TEXT("DirectInitializer.as"), TEXT(
		"class Pair {}; const Pair Value(6, Nested(7, 8)); "
		"int Declared(int Argument); int Empty(); int Defined() { return 7; }")}});
	const bool bCollected = Run.Session->CloseDeclarationBarrier();
	REQUIRE(bCollected);
	const auto Values = Run.Session->GetTranslationUnit()->Lookup(TEXT("Value"));
	REQUIRE(Values.Num() == 1);
	const auto* Value = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCVarDecl>(Values[0]);
	REQUIRE(Value != nullptr);
	CHECK(Value->GetTypeSyntax().bConst);
	CHECK(Value->HasDeferredInitializer());
	CHECK(Value->GetInitializer() == nullptr);
	TConstArrayView<uint8> Bytes;
	REQUIRE(Run.SourceManager.TryGetBytes(Value->GetDeferredInitializerRange(), Bytes));
	const FUTF8ToTCHAR Text(reinterpret_cast<const ANSICHAR*>(Bytes.GetData()), Bytes.Num());
	CHECK(FString(Text.Length(), Text.Get()) == FString(TEXT("(6, Nested(7, 8))")));
	for (const TCHAR* Name : {TEXT("Declared"), TEXT("Empty"), TEXT("Defined")})
	{
		const auto Found = Run.Session->GetTranslationUnit()->Lookup(Name);
		REQUIRE(Found.Num() == 1);
		CHECK(AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCFunctionDecl>(Found[0]) != nullptr);
	}
}

TEST_CASE("AngelscriptCore.Parser.ParserContracts.GlobalDirectInitializerMaterializesVerifiedConstructor", "[Parser][ParserContracts]")
{
	FSessionRun Run({{TEXT("DirectConstructor.as"), TEXT(
		"class Pair { int Value; Pair(int Input) { Value = Input; } }; "
		"const Pair Global(42); int Read() { return Global.Value; }")}});
	const bool bResolved = Run.ResolveDeclarations();
	REQUIRE(bResolved);
	CHECK(Run.Session->AnalyzeBodies(1));
	CHECK(Run.Session->VerifyAST());
	const auto Globals = Run.Session->GetTranslationUnit()->Lookup(TEXT("Global"));
	REQUIRE(Globals.Num() == 1);
	const auto* Global = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCVarDecl>(Globals[0]);
	REQUIRE(Global != nullptr);
	CHECK(Global->HasDirectInitializer());
	CHECK(Global->GetInitializer() != nullptr);
}

TEST_CASE("AngelscriptCore.Parser.ParserContracts.MalformedTypedFunctionPrototypesStillRecoverAtDeclarationCollection", "[Parser][ParserContracts]")
{
	for (const TCHAR* Source : {
		TEXT("int Bad(int First = 1, int Second); class Later {};"),
		TEXT("int Bad(int Value,); class Later {};"),
		TEXT("int Bad(int Value = ); class Later {};")})
	{
		FSessionRun Run({{TEXT("MalformedPrototype.as"), Source}});
		CHECK(Run.Session->CloseDeclarationBarrier());
		REQUIRE(Run.Session->GetFragments().Num() > 0);
		CHECK(Run.Session->GetFragments()[0].HasErrors());
		CHECK_FALSE(Run.Session->ResolveDeclarations(1));
		CHECK(Run.Session->GetTranslationUnit()->Lookup(TEXT("Bad")).IsEmpty());
		CHECK(Run.Session->GetTranslationUnit()->Lookup(TEXT("Later")).Num() == 1);
	}
}

TEST_CASE("AngelscriptCore.Parser.ParserContracts.ValidDeclarationCollectsFunctionG", "[Parser][ParserContracts]")
{
	const FString Source = TEXT("int G(){ return 7; }");
	FSessionRun Run({{TEXT("Contracts.as"), Source}});
	asCParser Parser(Run.Session->GetSema());
	(void)Parser;
	REQUIRE(Run.ResolveDeclarations());
	auto* G = Run.Function(TEXT("G"));
	REQUIRE(G != nullptr);
	CHECK(Run.Session->AnalyzeBodies(1));
	CHECK(G->GetBody() != nullptr);
	asCCollectingDiagnosticConsumer Consumer;
	Run.Diagnostics.EmitTo(Consumer);
	for (const asSDiagnosticRecord& Record : Consumer.GetRecords())
	{
		CHECK(Record.Severity != AS_NAMESPACE_QUALIFIER asEDiagnosticSeverity::Error);
	}
}
