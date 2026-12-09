#include "TestHarness.h"

#include "NativeEngineTestSupport.h"
#include "frontend/Parser/as_parser.h"

namespace ParserGrammarAndRecoveryTests_Private
{
	using FSessionRun = AngelscriptNativeEngineTest::FFrontendSessionRun;
}

namespace AngelscriptCoreTests_Parser_ParserGrammarAndRecoveryTests
{
	using namespace ParserGrammarAndRecoveryTests_Private;

	TEST_CASE("AngelscriptCore.Parser.Grammar.NestedTemplateRightShiftAndQualifiers", "[Parser][Grammar]")
	{
		const FString Source = TEXT(
			"class Box<T> { T Item; }\n"
			"class Pair<K, V> { K First; V Second; }\n"
			"void TakeNested(const Pair<int, Box<int>>& InRef, Box<Box<int>>@ OutHandle) {}\n");

		FSessionRun Run({{TEXT("NestedTemplates.as"), Source}});
		REQUIRE(Run.Session->CloseDeclarationBarrier());
		const auto Found = Run.Session->GetTranslationUnit()->Lookup(TEXT("TakeNested"));
		REQUIRE(Found.Num() == 1);
		const auto* Fn = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCFunctionDecl>(Found[0]);
		REQUIRE(Fn != nullptr);
		CHECK(Fn->GetParameters().Num() == 2);
		CHECK(Fn->GetParameters()[0]->GetTypeSyntax().bConst);
	}

	TEST_CASE("AngelscriptCore.Parser.Grammar.AccessSpecifiersAndModifiers", "[Parser][Grammar]")
	{
		const FString Source = TEXT(
			"class Widget {\n"
			"    private int Secret = 10;\n"
			"    protected int Guarded = 20;\n"
			"    int Read() const { return Secret + Guarded; }\n"
			"}\n"
			"class DerivedWidget : Widget {\n"
			"    int ReadGuarded() const { return Guarded; }\n"
			"}\n"
			"int Helper(Widget W) { return W.Read(); }\n");

		FSessionRun Run({{TEXT("AccessGrammar.as"), Source}});
		REQUIRE(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		CHECK(Run.Session->VerifyAST());
		const auto Found = Run.Session->GetTranslationUnit()->Lookup(TEXT("Widget"));
		REQUIRE(Found.Num() == 1);
	}

	TEST_CASE("AngelscriptCore.Parser.Grammar.ControlFlowSwitchAndLoops", "[Parser][Grammar]")
	{
		const FString Source = TEXT(
			"int Evaluate(int x) {\n"
			"    int acc = 0;\n"
			"    switch (x) {\n"
			"        case 0:\n"
			"            acc += 1;\n"
			"        case 1:\n"
			"            acc += 2;\n"
			"            break;\n"
			"        default:\n"
			"            acc += 10;\n"
			"            break;\n"
			"    }\n"
			"    int i = 0;\n"
			"    do {\n"
			"        acc += i;\n"
			"        ++i;\n"
			"    } while (i < 3);\n"
			"    return acc;\n"
			"}\n"
			"int UseFallthroughAsIdentifier(int fallthrough) {\n"
			"    int result = fallthrough + 1;\n"
			"    return result;\n"
			"}\n");

		FSessionRun Run({{TEXT("ControlFlowGrammar.as"), Source}});
		REQUIRE(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		CHECK(Run.Session->VerifyAST());
		auto* Fn = Run.Function(TEXT("Evaluate"));
		REQUIRE(Fn != nullptr);
		CHECK(Fn->GetBody() != nullptr);
		auto* IdentFn = Run.Function(TEXT("UseFallthroughAsIdentifier"));
		REQUIRE(IdentFn != nullptr);
		CHECK(IdentFn->GetBody() != nullptr);
	}

	TEST_CASE("AngelscriptCore.Parser.Recovery.MalformedDeclarationsAndStatementsStillCollectSurvivors", "[Parser][Recovery]")
	{
		const FString Source = TEXT(
			"int BrokenA(int x = ) { return 1; }\n"
			"class SurvivorClass { int Value = 42; }\n"
			"void BrokenB() { int a = ; int b = 2; }\n"
			"int SurvivorFunc() { return 7; }\n");

		FSessionRun Run({{TEXT("Recovery.as"), Source}});
		CHECK(Run.Session->CloseDeclarationBarrier());
		CHECK(Run.Session->GetTranslationUnit()->Lookup(TEXT("SurvivorClass")).Num() == 1);
		CHECK(Run.Session->GetTranslationUnit()->Lookup(TEXT("SurvivorFunc")).Num() == 1);
	}
}
