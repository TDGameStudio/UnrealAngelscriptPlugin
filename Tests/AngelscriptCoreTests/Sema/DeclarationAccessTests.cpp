#include "TestHarness.h"
#include "NativeEngineTestSupport.h"
#include "frontend/AST/as_ast_cast.h"

namespace DeclarationAccessTests
{
	using FSessionRun = AngelscriptNativeEngineTest::FFrontendSessionRun;
	TEST_CASE("AngelscriptCore.Sema.DeclarationsAccess.AccessLocalAndMixinAreOrdinaryIdentifiers", "[Sema][DeclarationsAccess]")
{
		const FString Script = TEXT(
			"class Holder {\n"
			"  int access = 1;\n"
			"  int local = 2;\n"
			"  int mixin = 3;\n"
			"  int Compute(int access, int local, int mixin) { return access + local + mixin; }\n"
			"}\n"
			"int Use(int access, int local, int mixin) { Holder H; return H.Compute(access, local, mixin); }\n");
		FSessionRun Run({{TEXT("FreedIdentifiers.as"), Script}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		const bool Verified = Run.Session->VerifyAST();
		{
			INFO(TCHAR_TO_UTF8(*FString(Run.Session->GetVerificationError())));
			CHECK(Verified);
		}
	}

	TEST_CASE("AngelscriptCore.Sema.DeclarationsAccess.RemovedAccessLocalAndScriptMixinSyntaxFailToCompile", "[Sema][DeclarationsAccess]")
{
		for (const TCHAR* Script : {
			TEXT("class Item { access Friends = private; access:Friends int Value; }"),
			TEXT("class Item { access:Missing int Value; }"),
			TEXT("local void Hidden() {}"),
			TEXT("mixin void Extend(int Value) {}"),
			TEXT("void Extend(int Value) mixin {}")})
		{
			FSessionRun Run({{TEXT("RemovedSyntax.as"), Script}});
			{
				INFO(TCHAR_TO_UTF8(*FString(Script)));
				CHECK_FALSE(Run.ResolveDeclarations());
			}
			CHECK_FALSE(Run.Session->VerifyAST());
		}
	}

	TEST_CASE("AngelscriptCore.Sema.DeclarationsAccess.ConversionDeclarationsRejectParametersAndVoidDestinations", "[Sema][DeclarationsAccess]")
{
		for (const TCHAR* Declaration : {TEXT("void opConv();"), TEXT("int opImplConv(int Extra);"), TEXT("void opCast();"), TEXT("int opImplCast(int Extra);")})
		{
			FSessionRun Run({{TEXT("InvalidConversionShape.as"), FString::Printf(TEXT("class Source { %s int Later(); }"), Declaration)}});
			{
				INFO(TCHAR_TO_UTF8(*FString(Declaration)));
				CHECK_FALSE(Run.ResolveDeclarations());
			}
			auto* Record = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCRecordDecl>(Run.Session->GetTranslationUnit()->GetDecls()[0]);
			REQUIRE((Record->Lookup(TEXT("Later")).Num()) == (1));
		}
	}

}
