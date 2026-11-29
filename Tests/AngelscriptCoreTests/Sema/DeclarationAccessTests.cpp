#include "TestHarness.h"
#include "NativeEngineTestSupport.h"
#include "frontend/AST/as_ast_cast.h"

namespace DeclarationAccessTests
{
	using FSessionRun = AngelscriptNativeEngineTest::FFrontendSessionRun;
	TEST_CASE("AngelscriptCore.Sema.DeclarationsAccess.PolicyKeepsOrderedSubjectsAndExactAuthoredModifierRanges", "[Sema][DeclarationsAccess]")
{
		const FString Script = TEXT("class Item { access Friends = private, Reader(readonly, inherited), *(editdefaults, inherited); access:Friends int Value; }");
		FSessionRun Run({{TEXT("PolicySource.as"), Script}});
		CHECK(Run.ResolveDeclarations());
		auto* Record = Run.Record(TEXT("Item"));
		auto* Policy = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCAccessSpecifierDecl>(Record->Lookup(TEXT("Friends"))[0]);
		REQUIRE((Policy) != nullptr);
		CHECK(Policy->GetStableIdentity().IsZero());
		CHECK(Policy->GetDeclContext() == Record);
		REQUIRE((Policy->GetPermissions().Num()) == (2));
		const auto& Named = Policy->GetPermissions()[0];
		const auto& Wildcard = Policy->GetPermissions()[1];
		CHECK((Named.Name) == (FString(TEXT("Reader"))));
		CHECK((Named.SubjectRange.Begin.ByteOffset) == (asUINT(Script.Find(TEXT("Reader")))));
		CHECK((Named.SubjectRange.Length()) == (asUINT(6)));
		REQUIRE((Named.Modifiers.Num()) == (2));
		CHECK(Named.Modifiers[0].Kind == AS_NAMESPACE_QUALIFIER asEAccessPermissionModifier::ReadOnly);
		CHECK((Named.Modifiers[0].Range.Begin.ByteOffset) == (asUINT(Script.Find(TEXT("readonly")))));
		CHECK(Wildcard.Subject == AS_NAMESPACE_QUALIFIER asEAccessPermissionSubject::Wildcard);
		CHECK(Wildcard.Name.IsEmpty());
		CHECK((Wildcard.SubjectRange.Length()) == (asUINT(1)));
		CHECK(Wildcard.Modifiers[1].Kind == AS_NAMESPACE_QUALIFIER asEAccessPermissionModifier::Inherited);
		auto* Variable = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCVarDecl>(Record->Lookup(TEXT("Value"))[0]);
		REQUIRE((Variable->GetAuthoredAccessUse()) != nullptr);
		CHECK(Variable->GetAuthoredAccessUse()->Resolved == Policy);
		CHECK((Variable->GetAuthoredAccessUse()->ColonRange.Length()) == (asUINT(1)));
		CHECK(Run.Session->AnalyzeBodies(1));
		const bool Verified = Run.Session->VerifyAST();
		{
			INFO(TCHAR_TO_UTF8(*FString(Run.Session->GetVerificationError())));
			CHECK(Verified);
		}
	}

	TEST_CASE("AngelscriptCore.Sema.DeclarationsAccess.ForwardPolicyUseResolvesAfterTheDeclarationBarrier", "[Sema][DeclarationsAccess]")
{
		FSessionRun Run({{TEXT("ForwardPolicy.as"), TEXT("class Item { access:Friends int Value; access:Friends int Read() const; access Friends = private, *(readonly); }")}});
		CHECK(Run.ResolveDeclarations());
		auto* Record = Run.Record(TEXT("Item"));
		auto* Policy = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCAccessSpecifierDecl>(Record->Lookup(TEXT("Friends"))[0]);
		auto* Function = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCFunctionDecl>(Record->Lookup(TEXT("Read"))[0]);
		REQUIRE((Function->GetAuthoredAccessUse()) != nullptr);
		CHECK(Function->GetAuthoredAccessUse()->Resolved == Policy);
		CHECK(Run.Session->AnalyzeBodies(1));
		const bool Verified = Run.Session->VerifyAST();
		{
			INFO(TCHAR_TO_UTF8(*FString(Run.Session->GetVerificationError())));
			CHECK(Verified);
		}
	}

	TEST_CASE("AngelscriptCore.Sema.DeclarationsAccess.MissingDuplicateAndForeignPoliciesCannotBecomeResolvedDefinitions", "[Sema][DeclarationsAccess]")
{
		for (const TCHAR* Script : {
			TEXT("class Item { access:Missing int Value; }"),
			TEXT("class Item { access Friends = private; access Friends = protected; access:Friends int Value; }"),
			TEXT("class Base { access Friends = protected; } class Item : Base { access:Friends int Value; }")})
		{
			FSessionRun Run({{TEXT("InvalidPolicyBinding.as"), Script}});
			{
				INFO(TCHAR_TO_UTF8(*FString(Script)));
				CHECK_FALSE(Run.ResolveDeclarations());
			}
			CHECK_FALSE(Run.Session->VerifyAST());
		}
	}

	TEST_CASE("AngelscriptCore.Sema.DeclarationsAccess.MalformedPolicyRecoversTheFollowingOrdinaryDeclaration", "[Sema][DeclarationsAccess]")
{
		for (const TCHAR* Policy : {
			TEXT("access Broken = public;"), TEXT("access Broken = private, Reader(unknown);"),
			TEXT("access Broken = private, ;"), TEXT("access:Broken private int Hidden;")})
		{
			FSessionRun Run({{TEXT("PolicyRecovery.as"), FString::Printf(TEXT("class Item { %s int Later; }"), Policy)}});
			{
				INFO(TCHAR_TO_UTF8(*FString(Policy)));
				CHECK_FALSE(Run.ResolveDeclarations());
			}
			auto* Record = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCRecordDecl>(Run.Session->GetTranslationUnit()->GetDecls()[0]);
			REQUIRE((Record->Lookup(TEXT("Later")).Num()) == (1));
		}
	}

	TEST_CASE("AngelscriptCore.Sema.DeclarationsAccess.PolicyDeclarationAndUseAreNotGlobalLanguageConstructs", "[Sema][DeclarationsAccess]")
{
		for (const TCHAR* Script : {TEXT("access Friends = private; int Later;"), TEXT("access:Friends int Hidden; int Later;")})
		{
			FSessionRun Run({{TEXT("GlobalPolicy.as"), Script}});
			CHECK_FALSE(Run.ResolveDeclarations());
			REQUIRE((Run.Session->GetTranslationUnit()->Lookup(TEXT("Later")).Num()) == (1));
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
