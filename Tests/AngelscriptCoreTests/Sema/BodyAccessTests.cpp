#include "TestHarness.h"
#include "NativeEngineTestSupport.h"
#include "frontend/AST/as_ast_cast.h"

namespace BodyAccessTests
{
	using FSessionRun = AngelscriptNativeEngineTest::FFrontendSessionRun;

	TEST_CASE("AngelscriptCore.Sema.BodiesAccess.PrivateMemberDeniedToExternalCallerAndLaterStatementSurvives", "[Sema][BodiesAccess]")
	{
		FSessionRun Run({{TEXT("PrivateAccess.as"), TEXT("class Item { private int Value; } int F(Item Obj) { Obj.Value; return 9; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK_FALSE(Run.Session->AnalyzeBodies(1));
		CHECK(Run.Session->SerializeStableBodyDiagnostics().Contains(TEXT("inaccessible-member")));
		auto* Body = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Run.Function(TEXT("F"))->GetBody());
		CHECK((AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCReturnStmt>(Body->GetStatements().Last())->GetValue())->GetValue()) == (9ll));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesAccess.OwnerAlwaysRetainsFullAccessToPrivateMembers", "[Sema][BodiesAccess]")
	{
		FSessionRun Run({{TEXT("OwnerAccess.as"), TEXT("class Item { private int Value; int F() { Value = 42; return Value; } }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		const bool Verified = Run.Session->VerifyAST();
		{
			INFO(TCHAR_TO_UTF8(*FString(Run.Session->GetVerificationError())));
			CHECK(Verified);
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesAccess.ProtectedMemberGrantsDerivedCallerButNotUnrelatedCaller", "[Sema][BodiesAccess]")
	{
		FSessionRun Derived({{TEXT("ProtectedDerived.as"), TEXT("class Base { protected int Value; } class Child : Base { int Read() { Value = 42; return Value; } }")}});
		CHECK(Derived.ResolveDeclarations());
		CHECK(Derived.Session->AnalyzeBodies(1));
		const bool Verified = Derived.Session->VerifyAST();
		{
			INFO(TCHAR_TO_UTF8(*FString(Derived.Session->GetVerificationError())));
			CHECK(Verified);
		}
		FSessionRun Other({{TEXT("ProtectedUnrelated.as"), TEXT("class Base { protected int Value; } int F(Base Obj) { return Obj.Value; }")}});
		CHECK(Other.ResolveDeclarations());
		CHECK_FALSE(Other.Session->AnalyzeBodies(1));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesAccess.DefaultsOnlyMethodAllowedInDefaultConstructorAndDeniedInOrdinaryFunction", "[Sema][BodiesAccess]")
	{
		FSessionRun Allowed({{TEXT("DefaultsCtor.as"), TEXT("class Item { void SetInitial() defaults {} Item() { SetInitial(); } }")}});
		CHECK(Allowed.ResolveDeclarations());
		CHECK(Allowed.Session->AnalyzeBodies(1));
		CHECK(Allowed.Session->VerifyAST());

		FSessionRun Denied({{TEXT("DefaultsOrdinary.as"), TEXT("class Item { void SetInitial() defaults {} void Run() { SetInitial(); } }")}});
		CHECK(Denied.ResolveDeclarations());
		CHECK_FALSE(Denied.Session->AnalyzeBodies(1));
	}
}
