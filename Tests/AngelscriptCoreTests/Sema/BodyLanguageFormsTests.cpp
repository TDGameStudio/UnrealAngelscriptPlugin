#include "TestHarness.h"
#include "NativeEngineTestSupport.h"
#include "frontend/AST/as_ast_cast.h"
#include "frontend/AST/as_ast_visitor.h"

namespace BodyLanguageFormsTests
{
	using FSessionRun = AngelscriptNativeEngineTest::FFrontendSessionRun;

	TEST_CASE("AngelscriptCore.Sema.BodiesLanguageForms.ImplicitFieldReceiverIsARealThisExpression", "[Sema][BodiesLanguageForms]")
{
		FSessionRun Run({{TEXT("This.as"), TEXT("class Item { int Value; int Read() { return Value; } }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Record = Run.Record(TEXT("Item"));
		auto* Method = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCFunctionDecl>(Record->Lookup(TEXT("Read"))[0]);
		auto* Body = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Method->GetBody());
		auto* Value = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCReturnStmt>(Body->GetStatements()[0])->GetValue();
		auto* Member = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCMemberExpr>(Value);
		REQUIRE((Member) != nullptr);
		auto* This = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCThisExpr>(Member->GetBase());
		REQUIRE((This) != nullptr);
		CHECK(This->IsImplicit());
		CHECK(This->GetRecord() == Record);
		CHECK(This->GetExpressionQualType().IsHandle());
		CHECK(This->GetValueCategory() == AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue);
		const bool Verified = Run.Session->VerifyAST();
		{
			INFO(TCHAR_TO_UTF8(*FString(Run.Session->GetVerificationError())));
			CHECK(Verified);
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesLanguageForms.ConstMethodCannotMutateImplicitReceiver", "[Sema][BodiesLanguageForms]")
{
		for (const TCHAR* Operation : {TEXT("Value = 1"), TEXT("this.Value = 1"), TEXT("Mutate()")})
		{
			FSessionRun Run({{TEXT("ConstThis.as"), FString::Printf(TEXT("class Item { int Value; void Mutate(); void Read() const { %s; } }"), Operation)}});
			CHECK(Run.ResolveDeclarations());
			CHECK_FALSE(Run.Session->AnalyzeBodies(1));
			CHECK_FALSE(Run.Session->VerifyAST());
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesLanguageForms.ThisReferenceBindingPreservesConstAndRejectsOtherHandles", "[Sema][BodiesLanguageForms]")
{
		for (const TCHAR* Source : {
			TEXT("struct Item { Item& Self() const { return this; } }"),
			TEXT("class Item { Item& OtherReference(Item@ Other) { return Other; } }")})
		{
			FSessionRun Run({{TEXT("ThisReference.as"), Source}});
			CHECK(Run.ResolveDeclarations());
			CHECK_FALSE(Run.Session->AnalyzeBodies(1));
			CHECK_FALSE(Run.Session->VerifyAST());
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesLanguageForms.SourceOrderingRequiresAnIntegerComparisonResult", "[Sema][BodiesLanguageForms]")
{
		FSessionRun Run({{TEXT("OrderingResult.as"), TEXT(
			"struct Item { bool opCmp(const Item& Other) const { return true; } } "
			"bool Compare() { Item Left; Item Right; return Left < Right; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK_FALSE(Run.Session->AnalyzeBodies(1));
		CHECK_FALSE(Run.Session->VerifyAST());
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesLanguageForms.PrivateMemberIsReadableWithinOwnerButNotOutside", "[Sema][BodiesLanguageForms]")
{
		FSessionRun Owner({{TEXT("PrivateOwner.as"), TEXT("class Item { private int Value; int Read() { return Value; } }")}});
		CHECK(Owner.ResolveDeclarations());
		CHECK(Owner.Session->AnalyzeBodies(1));
		const bool Verified = Owner.Session->VerifyAST();
		{
			INFO(TCHAR_TO_UTF8(*FString(Owner.Session->GetVerificationError())));
			CHECK(Verified);
		}
		FSessionRun Outside({{TEXT("PrivateOutside.as"), TEXT("class Item { private int Value; } int F(Item Obj) { return Obj.Value; }")}});
		CHECK(Outside.ResolveDeclarations());
		CHECK_FALSE(Outside.Session->AnalyzeBodies(1));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesLanguageForms.ProtectedMemberIsVisibleThroughTheDerivedLexicalOwner", "[Sema][BodiesLanguageForms]")
{
		FSessionRun Run({{TEXT("Protected.as"), TEXT("class Base { protected int Value; } class Derived : Base { int Read() { return Value; } }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		const bool Verified = Run.Session->VerifyAST();
		{
			INFO(TCHAR_TO_UTF8(*FString(Run.Session->GetVerificationError())));
			CHECK(Verified);
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesLanguageForms.MultipleDeclaratorsRemainInTheSurroundingScope", "[Sema][BodiesLanguageForms]")
{
		FSessionRun Run({{TEXT("Multiple.as"), TEXT("int F() { int First = 1, Second = First + 2; return Second; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Body = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Run.Function(TEXT("F"))->GetBody());
		auto* Group = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCDeclGroupStmt>(Body->GetStatements()[0]);
		REQUIRE((Group) != nullptr);
		REQUIRE((Group->GetDeclarations().Num()) == (2));
		auto* Return = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCReturnStmt>(Body->GetStatements()[1]);
		CHECK(AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCDeclRefExpr>(Return->GetValue())->GetDecl() == AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCDeclStmt>(Group->GetDeclarations()[1])->GetDeclaration());
		CHECK(Run.Session->VerifyAST());
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesLanguageForms.MixinMemberSyntaxCallsTheActualGlobalFunctionWithReceiver", "[Sema][BodiesLanguageForms]")
{
		FSessionRun Run({{TEXT("Mixin.as"), TEXT("class Item { int Value; } mixin int Plus(const Item&in Self, int Amount) { return Self.Value + Amount; } int F(Item Obj) { return Obj.Plus(2); }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Body = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Run.Function(TEXT("F"))->GetBody());
		auto* Call = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCallExpr>(AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCReturnStmt>(Body->GetStatements()[0])->GetValue());
		auto* Callee = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCDeclRefExpr>(Call->GetCallee());
		REQUIRE((Callee) != nullptr);
		CHECK(Callee->GetDecl() == Run.Function(TEXT("Plus")));
		REQUIRE((Call->GetArguments().Num()) == (2));
		CHECK(Run.Session->VerifyAST());
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesLanguageForms.ImplicitMixinReceiverPreservesConstObjectBinding", "[Sema][BodiesLanguageForms]")
{
		FSessionRun Run({{TEXT("ImplicitMixin.as"), TEXT("class Item { int Value; int Read() const { return Plus(2); } } mixin int Plus(const Item&in Self, int Amount) { return Self.Value + Amount; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		const bool Verified = Run.Session->VerifyAST();
		{
			INFO(TCHAR_TO_UTF8(*FString(Run.Session->GetVerificationError())));
			CHECK(Verified);
		}
		FSessionRun Invalid({{TEXT("ConstMixin.as"), TEXT("class Item { int Value; int Read() const { return Plus(2); } } mixin int Plus(Item&inout Self, int Amount) { Self.Value += Amount; return Self.Value; }")}});
		CHECK(Invalid.ResolveDeclarations());
		CHECK_FALSE(Invalid.Session->AnalyzeBodies(1));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesLanguageForms.MixinIsNotAnOrdinaryGlobalOverload", "[Sema][BodiesLanguageForms]")
{
		FSessionRun Run({{TEXT("MixinGlobal.as"), TEXT("class Item {} mixin int Plus(const Item&in Self) { return 1; } int F(Item Obj) { return Plus(Obj); }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK_FALSE(Run.Session->AnalyzeBodies(1));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesLanguageForms.NoDiscardWarnsOnlyWhenTheCallResultIsDiscarded", "[Sema][BodiesLanguageForms]")
{
		FSessionRun Discarded({{TEXT("Discarded.as"), TEXT("int Read() no_discard { return 1; } void F() { Read(); }")}});
		CHECK(Discarded.ResolveDeclarations());
		CHECK(Discarded.Session->AnalyzeBodies(1));
		AS_NAMESPACE_QUALIFIER asCCollectingDiagnosticConsumer Diagnostics;
		Discarded.Diagnostics.EmitTo(Diagnostics);
		REQUIRE((Diagnostics.GetRecords().Num()) == (1));
		CHECK(Diagnostics.GetRecords()[0].Severity == AS_NAMESPACE_QUALIFIER asEDiagnosticSeverity::Warning);
		FSessionRun Used({{TEXT("Used.as"), TEXT("int Read() no_discard { return 1; } int F() { return Read(); }")}});
		CHECK(Used.ResolveDeclarations());
		CHECK(Used.Session->AnalyzeBodies(1));
		CHECK((Used.Diagnostics.GetPendingCount()) == (asUINT(0)));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesLanguageForms.DeprecatedCallReportsAWarningWithoutDiscardingTheTypedResult", "[Sema][BodiesLanguageForms]")
{
		FSessionRun Run({{TEXT("Deprecated.as"), TEXT("int Old() deprecated { return 1; } int F() { return Old(); }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		AS_NAMESPACE_QUALIFIER asCCollectingDiagnosticConsumer Diagnostics;
		Run.Diagnostics.EmitTo(Diagnostics);
		REQUIRE((Diagnostics.GetRecords().Num()) == (1));
		CHECK(Diagnostics.GetRecords()[0].Severity == AS_NAMESPACE_QUALIFIER asEDiagnosticSeverity::Warning);
		CHECK(Run.Session->VerifyAST());
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesLanguageForms.CompoundAssignsAnalyzeWithoutPublication", "[Sema][BodiesLanguageForms]")
{
		FSessionRun Run({{TEXT("Compound.as"), TEXT(
			"int F(){ int A = 12; A += 3; A -= 2; A *= 4; A /= 2; A %= 5; return A; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		CHECK(Run.Session->VerifyAST());
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesLanguageForms.InRangeShiftsAnalyzeWithoutPublication", "[Sema][BodiesLanguageForms]")
{
		FSessionRun Run({{TEXT("Shifts.as"), TEXT(
			"int Shl(int A, int B){ return A << B; } "
			"int LogicalShr(int A, int B){ return A >> B; } "
			"int ArithmeticShr(int A, int B){ return A >>> B; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		CHECK(Run.Session->VerifyAST());
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesLanguageForms.IntPlusBoolRejectsWithoutBody", "[Sema][BodiesLanguageForms]")
{
		FSessionRun Run({{TEXT("TypeRej.as"), TEXT("int F(int A, bool B){ return A + B; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK_FALSE(Run.Session->AnalyzeBodies(1));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesLanguageForms.ConstAndNonLvalueAssignmentReject", "[Sema][BodiesLanguageForms]")
{
		FSessionRun ConstRun({{TEXT("ConstAssign.as"), TEXT("int F(){ const int A = 1; A = 2; return A; }")}});
		CHECK(ConstRun.ResolveDeclarations());
		CHECK_FALSE(ConstRun.Session->AnalyzeBodies(1));
		FSessionRun LiteralRun({{TEXT("LiteralAssign.as"), TEXT("int F(){ 1 = 2; return 0; }")}});
		CHECK(LiteralRun.ResolveDeclarations());
		CHECK_FALSE(LiteralRun.Session->AnalyzeBodies(1));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesLanguageForms.FloatBitwiseRejects", "[Sema][BodiesLanguageForms]")
{
		FSessionRun Run({{TEXT("FloatBit.as"), TEXT("double F(double A, double B){ return A & B; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK_FALSE(Run.Session->AnalyzeBodies(1));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesLanguageForms.UnrelatedObjectCastRejects", "[Sema][BodiesLanguageForms]")
{
		FSessionRun Run({{TEXT("ObjCast.as"), TEXT("class A {} class B {} B@ F(A@ Value){ return cast<B>(Value); }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK_FALSE(Run.Session->AnalyzeBodies(1));
	}

}
