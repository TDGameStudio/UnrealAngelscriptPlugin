#include "TestHarness.h"
#include "NativeEngineTestSupport.h"
#include "frontend/AST/as_ast_cast.h"

namespace BodyAccessTests
{
	using FSessionRun = AngelscriptNativeEngineTest::FFrontendSessionRun;
	TEST_CASE("AngelscriptCore.Sema.BodiesAccess.NamedGlobalCallerReceivesReadAndWritePermission", "[Sema][BodiesAccess]")
{
		FSessionRun Run({{TEXT("NamedAccess.as"), TEXT("class Item { access Friends = private, Edit; access:Friends int Value; } int Edit(Item Obj) { Obj.Value = 42; return Obj.Value; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		const bool Verified = Run.Session->VerifyAST();
		{
			INFO(TCHAR_TO_UTF8(*FString(Run.Session->GetVerificationError())));
			CHECK(Verified);
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesAccess.UnlistedCallerCannotReadAndLaterStatementSurvives", "[Sema][BodiesAccess]")
{
		FSessionRun Run({{TEXT("DeniedAccess.as"), TEXT("class Item { access Friends = private, Allowed; access:Friends int Value; } int F(Item Obj) { Obj.Value; return 9; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK_FALSE(Run.Session->AnalyzeBodies(1));
		CHECK(Run.Session->SerializeStableBodyDiagnostics().Contains(TEXT("inaccessible-member")));
		auto* Body = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Run.Function(TEXT("F"))->GetBody());
		CHECK((AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCReturnStmt>(Body->GetStatements().Last())->GetValue())->GetValue()) == (9ll));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesAccess.WildcardReadonlyPreservesReadableLValueButForbidsMutation", "[Sema][BodiesAccess]")
{
		FSessionRun Read({{TEXT("ReadAccess.as"), TEXT("class Item { access View = private, *(readonly); access:View int Value; } int F(Item Obj) { return Obj.Value; }")}});
		CHECK(Read.ResolveDeclarations());
		CHECK(Read.Session->AnalyzeBodies(1));
		auto* Body = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Read.Function(TEXT("F"))->GetBody());
		auto* Member = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCMemberExpr>(AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCReturnStmt>(Body->GetStatements()[0])->GetValue());
		CHECK(Member->IsReadOnly());
		CHECK(Member->GetValueCategory() == AS_NAMESPACE_QUALIFIER asEValueCategory::LValue);
		const bool Verified = Read.Session->VerifyAST();
		{
			INFO(TCHAR_TO_UTF8(*FString(Read.Session->GetVerificationError())));
			CHECK(Verified);
		}
		for (const TCHAR* Write : {TEXT("Obj.Value = 1"), TEXT("Obj.Value += 1"), TEXT("++Obj.Value"), TEXT("(Obj.Value) = 1")})
		{
			FSessionRun Denied({{TEXT("WriteDenied.as"), FString::Printf(TEXT("class Item { access View = private, *(readonly); access:View int Value; } void F(Item Obj) { %s; }"), Write)}});
			CHECK(Denied.ResolveDeclarations());
			{
				INFO(TCHAR_TO_UTF8(*FString(Write)));
				CHECK_FALSE(Denied.Session->AnalyzeBodies(1));
			}
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesAccess.WildcardWithoutModifiersDoesNotAccidentallyGrantPublicAccess", "[Sema][BodiesAccess]")
{
		FSessionRun Run({{TEXT("BareWildcard.as"), TEXT("class Item { access Nothing = private, *; access:Nothing int Value; } int F(Item Obj) { return Obj.Value; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK_FALSE(Run.Session->AnalyzeBodies(1));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesAccess.OwnerAlwaysRetainsFullAccessToItsOwnPolicy", "[Sema][BodiesAccess]")
{
		FSessionRun Run({{TEXT("OwnerAccess.as"), TEXT("class Item { access View = private, *(readonly); access:View int Value; int F() { Value = 42; return Value; } }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		const bool Verified = Run.Session->VerifyAST();
		{
			INFO(TCHAR_TO_UTF8(*FString(Run.Session->GetVerificationError())));
			CHECK(Verified);
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesAccess.ProtectedPolicyGrantsDerivedCallerButNotUnrelatedCaller", "[Sema][BodiesAccess]")
{
		FSessionRun Derived({{TEXT("ProtectedPolicy.as"), TEXT("class Base { access Family = protected; access:Family int Value; } class Child : Base { int Read() { Value = 42; return Value; } }")}});
		CHECK(Derived.ResolveDeclarations());
		CHECK(Derived.Session->AnalyzeBodies(1));
		const bool Verified = Derived.Session->VerifyAST();
		{
			INFO(TCHAR_TO_UTF8(*FString(Derived.Session->GetVerificationError())));
			CHECK(Verified);
		}
		FSessionRun Other({{TEXT("UnrelatedPolicy.as"), TEXT("class Base { access Family = protected; access:Family int Value; } int F(Base Obj) { return Obj.Value; }")}});
		CHECK(Other.ResolveDeclarations());
		CHECK_FALSE(Other.Session->AnalyzeBodies(1));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesAccess.NamedCallerTypeAndNamespaceAreIndependentPermissionSubjects", "[Sema][BodiesAccess]")
{
		for (const TCHAR* Subject : {TEXT("Reader"), TEXT("Tools")})
		{
			FSessionRun Run({{TEXT("NamedSubject.as"), FString::Printf(TEXT("class Item { access Friends = private, %s; access:Friends int Value; } namespace Tools { class Reader { int F(Item Obj) { return Obj.Value; } } }"), Subject)}});
			CHECK(Run.ResolveDeclarations());
			{
				INFO(TCHAR_TO_UTF8(*FString(Subject)));
				CHECK(Run.Session->AnalyzeBodies(1));
			}
			const bool Verified = Run.Session->VerifyAST();
			{
				INFO(TCHAR_TO_UTF8(*FString(Run.Session->GetVerificationError())));
				CHECK(Verified);
			}
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesAccess.InheritedSubjectPermissionFollowsCallerBasesOnlyWhenRequested", "[Sema][BodiesAccess]")
{
		for (const bool Inherited : {false, true})
		{
			FSessionRun Run({{TEXT("InheritedSubject.as"), FString::Printf(TEXT("class Item { access Friends = private, Reader%s; access:Friends int Value; } class Reader {} class Child : Reader { int F(Item Obj) { return Obj.Value; } }"), Inherited ? TEXT("(inherited)") : TEXT(""))}});
			CHECK(Run.ResolveDeclarations());
			CHECK((Run.Session->AnalyzeBodies(1)) == (Inherited));
			if (Inherited) { const bool Verified = Run.Session->VerifyAST(); {
				INFO(TCHAR_TO_UTF8(*FString(Run.Session->GetVerificationError())));
				CHECK(Verified);
			} }
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesAccess.ReadonlyMethodPolicyAllowsConstCallsButNotMutableCalls", "[Sema][BodiesAccess]")
{
		FSessionRun Read({{TEXT("ReadonlyMethod.as"), TEXT("class Item { access View = private, *(readonly); access:View int Read() const; access:View void Mutate(); } int F(Item Obj) { return Obj.Read(); }")}});
		CHECK(Read.ResolveDeclarations());
		CHECK(Read.Session->AnalyzeBodies(1));
		const bool Verified = Read.Session->VerifyAST();
		{
			INFO(TCHAR_TO_UTF8(*FString(Read.Session->GetVerificationError())));
			CHECK(Verified);
		}
		FSessionRun Write({{TEXT("ReadonlyMethodDenied.as"), TEXT("class Item { access View = private, *(readonly); access:View void Mutate(); } void F(Item Obj) { Obj.Mutate(); }")}});
		CHECK(Write.ResolveDeclarations());
		CHECK_FALSE(Write.Session->AnalyzeBodies(1));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesAccess.EditDefaultsOnlyPermissionRequiresAnActualDefaultsContext", "[Sema][BodiesAccess]")
{
		for (const bool Defaults : {false, true})
		{
			FSessionRun Run({{TEXT("EditDefaults.as"), FString::Printf(TEXT("class Item { access Edit = private, F(editdefaults); access:Edit int Value; } int F(Item Obj)%s { Obj.Value = 42; return Obj.Value; }"), Defaults ? TEXT(" defaults") : TEXT(""))}});
			CHECK(Run.ResolveDeclarations());
			CHECK((Run.Session->AnalyzeBodies(1)) == (Defaults));
			if (Defaults) { const bool Verified = Run.Session->VerifyAST(); {
				INFO(TCHAR_TO_UTF8(*FString(Run.Session->GetVerificationError())));
				CHECK(Verified);
			} }
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesAccess.RepeatedWildcardPermissionsUnionReadAndEditWithoutGrantingOrdinaryWrite", "[Sema][BodiesAccess]")
{
		const FString Definitions = TEXT("class Item { access Edit = private, *(readonly), *(editdefaults, inherited); access:Edit int Value; } ");
		FSessionRun Defaults({{TEXT("WildcardUnion.as"), Definitions + TEXT("void F(Item Obj) defaults { Obj.Value = 42; }")}});
		CHECK(Defaults.ResolveDeclarations());
		CHECK(Defaults.Session->AnalyzeBodies(1));
		const bool Verified = Defaults.Session->VerifyAST();
		{
			INFO(TCHAR_TO_UTF8(*FString(Defaults.Session->GetVerificationError())));
			CHECK(Verified);
		}
		FSessionRun Ordinary({{TEXT("WildcardUnionDenied.as"), Definitions + TEXT("void F(Item Obj) { Obj.Value = 42; }")}});
		CHECK(Ordinary.ResolveDeclarations());
		CHECK_FALSE(Ordinary.Session->AnalyzeBodies(1));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesAccess.OrdinaryConstructorDoesNotAcquireEditDefaultsPermission", "[Sema][BodiesAccess]")
{
		FSessionRun Run({{TEXT("ConstructorAccess.as"), TEXT("class Item { access Edit = private, *(editdefaults); access:Edit int Value; } class User { User(Item Obj) { Obj.Value = 42; } }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK_FALSE(Run.Session->AnalyzeBodies(1));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesAccess.EditorOnlyAccessHonorsExplicitTypeContext", "[Sema][BodiesAccess]")
{
		const FString Script = TEXT("class Item { access Edit = private, *(editdefaults); access:Edit int Value; } void Editor_Paint(Item Obj) { Obj.Value = 42; }");
		for (const bool AllowEditor : {false, true})
		{
			AS_NAMESPACE_QUALIFIER asSTypeContextOptions Options;
			Options.AllowEditorOnlyAccess = AllowEditor;
			auto Context = MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>(Options);
			FSessionRun Run({{TEXT("EditorAccess.as"), Script}}, {}, Context);
			CHECK(Run.ResolveDeclarations());
			CHECK((Run.Session->AnalyzeBodies(1)) == (AllowEditor));
			if (AllowEditor)
			{
				const bool Verified = Run.Session->VerifyAST();
				{
					INFO(TCHAR_TO_UTF8(*FString(Run.Session->GetVerificationError())));
					CHECK(Verified);
				}
			}
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesAccess.DefaultsOnlyAndConstructionUnsafeCallsHaveDistinctBoundaries", "[Sema][BodiesAccess]")
{
		for (const TCHAR* Script : {
			TEXT("void Edit() defaults; void F() { Edit(); }"),
			TEXT("void Unsafe() unsafe_during_construction; class Item { Item() { Unsafe(); } }"),
			TEXT("void Unsafe() unsafe_during_construction; class Item { default Unsafe(); }")})
		{
			FSessionRun Run({{TEXT("ContextCall.as"), Script}});
			CHECK(Run.ResolveDeclarations());
			{
				INFO(TCHAR_TO_UTF8(*FString(Script)));
				CHECK_FALSE(Run.Session->AnalyzeBodies(1));
			}
		}
	}

}
