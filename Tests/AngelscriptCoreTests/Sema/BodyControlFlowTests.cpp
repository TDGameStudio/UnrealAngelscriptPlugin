#include "TestHarness.h"
#include "NativeEngineTestSupport.h"
#include "frontend/AST/as_ast_cast.h"

namespace BodyControlFlowTests
{
	using FSessionRun = AngelscriptNativeEngineTest::FFrontendSessionRun;

	static AS_NAMESPACE_QUALIFIER asCCompoundStmt* BodyOf(const FSessionRun& Run, const TCHAR* Name)
	{
		AS_NAMESPACE_QUALIFIER asCFunctionDecl* Function = Run.Function(Name);
		return Function ? AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Function->GetBody()) : nullptr;
	}

	static AS_NAMESPACE_QUALIFIER asCDeclStmt* DeclarationAt(AS_NAMESPACE_QUALIFIER asCCompoundStmt& Body, int32 Index)
	{
		return Body.GetStatements().IsValidIndex(Index)
			? AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCDeclStmt>(Body.GetStatements()[Index]) : nullptr;
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesControlFlow.LocalAutoUsesTheInitializerCanonicalQualType", "[Sema][BodiesControlFlow]")
{
		FSessionRun Run({{TEXT("AutoLocals.as"),
			TEXT("class Item {} int F(Item@ Input) { auto A = 1; const auto B = A; auto@ Copy = Input; return B; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		AS_NAMESPACE_QUALIFIER asCCompoundStmt* Body = BodyOf(Run, TEXT("F"));
		REQUIRE((Body) != nullptr);
		auto* A = DeclarationAt(*Body, 0);
		auto* B = DeclarationAt(*Body, 1);
		auto* Copy = DeclarationAt(*Body, 2);
		REQUIRE((A) != nullptr);
		REQUIRE((B) != nullptr);
		REQUIRE((Copy) != nullptr);
		CHECK(A->GetDeclaration()->GetResolvedQualType().IsValid());
		CHECK_FALSE(A->GetDeclaration()->GetResolvedQualType().IsConst());
		CHECK(B->GetDeclaration()->GetResolvedQualType().IsConst());
		CHECK(Copy->GetDeclaration()->GetResolvedQualType().IsHandle());
		CHECK_FALSE(Copy->GetDeclaration()->GetResolvedQualType().IsReference());
		CHECK(Run.Session->VerifyAST());
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesControlFlow.LocalAutoRequiresAConcreteTypedInitializer", "[Sema][BodiesControlFlow]")
{
		for (const TCHAR* Body :
			{TEXT("auto Missing;"), TEXT("auto Value = null;"), TEXT("auto Values = {1, 2};")})
		{
			FSessionRun Run({{TEXT("InvalidAuto.as"),
				FString::Printf(TEXT("int F() { %s return 0; }"), Body)}});
			CHECK(Run.ResolveDeclarations());
			CHECK_FALSE(Run.Session->AnalyzeBodies(1));
			REQUIRE((Run.BodyFragment(TEXT("F"))) != nullptr);
			CHECK(Run.BodyFragment(TEXT("F"))->HasErrors());
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesControlFlow.ForRetainsMultipleInitializersAndIncrementsInAuthoredOrder", "[Sema][BodiesControlFlow]")
{
		FSessionRun Run({{TEXT("ForPhases.as"),
			TEXT("int F() { for (int First = 0, Second = 1; First < 3; First++, Second += First) { if (Second > 4) continue; } return 0; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		AS_NAMESPACE_QUALIFIER asCCompoundStmt* Body = BodyOf(Run, TEXT("F"));
		REQUIRE((Body) != nullptr);
		auto* For = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCForStmt>(Body->GetStatements()[0]);
		REQUIRE((For) != nullptr);
		REQUIRE((For->GetInitializers().Num()) == (2));
		REQUIRE((For->GetIncrements().Num()) == (2));
		auto* First = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCDeclStmt>(For->GetInitializers()[0])->GetDeclaration();
		auto* Second = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCDeclStmt>(For->GetInitializers()[1])->GetDeclaration();
		auto* FirstIncrement = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCUnaryOperator>(For->GetIncrements()[0]);
		auto* SecondIncrement = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCBinaryOperator>(For->GetIncrements()[1]);
		CHECK(AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCDeclRefExpr>(FirstIncrement->GetOperand())->GetDecl() == First);
		CHECK(AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCDeclRefExpr>(SecondIncrement->GetLeft())->GetDecl() == Second);
		CHECK(AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCDeclRefExpr>(SecondIncrement->GetRight())->GetDecl() == First);
		auto* ControlledBody = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(For->GetBody());
		auto* If = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCIfStmt>(ControlledBody->GetStatements()[0]);
		auto* ContinueScope = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(If->GetThen());
		CHECK(AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCContinueStmt>(ContinueScope->GetStatements()[0])->GetTarget() == For);
		CHECK(Run.Session->VerifyAST());
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesControlFlow.SwitchRetainsNormalizedCasesAndExactControlTargets", "[Sema][BodiesControlFlow]")
{
		FSessionRun Run({{TEXT("Switch.as"),
			TEXT("int F(int Value) { switch (Value) { case 1: Value += 1; break; case 2: break; default: return Value; } return Value; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Switch = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCSwitchStmt>(BodyOf(Run, TEXT("F"))->GetStatements()[0]);
		REQUIRE((Switch) != nullptr);
		REQUIRE((Switch->GetClauses().Num()) == (3));
		auto* First = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCaseStmt>(Switch->GetClauses()[0]);
		auto* Second = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCaseStmt>(Switch->GetClauses()[1]);
		CHECK(First->HasResolvedValue());
		CHECK((First->GetResolvedValueBits()) == (static_cast<uint64>(1)));
		CHECK((Second->GetResolvedValueBits()) == (static_cast<uint64>(2)));
		CHECK(AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCBreakStmt>(First->GetStatements().Last())->GetTarget() == Switch);
		CHECK(AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCBreakStmt>(Second->GetStatements().Last())->GetTarget() == Switch);
		CHECK(Run.Session->VerifyAST());
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesControlFlow.DefaultOnlyAndNonFinalDefaultRemainAuthoredClauses", "[Sema][BodiesControlFlow]")
{
		FSessionRun Run({{TEXT("DefaultOrder.as"),
			TEXT("int Only(int Value) { switch (Value) { default: break; } return Value; } "
				"int Ordered(int Value) { switch (Value) { default: break; case 7: break; } return Value; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Only = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCSwitchStmt>(BodyOf(Run, TEXT("Only"))->GetStatements()[0]);
		auto* Ordered = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCSwitchStmt>(BodyOf(Run, TEXT("Ordered"))->GetStatements()[0]);
		REQUIRE((Only->GetClauses().Num()) == (1));
		REQUIRE((AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCDefaultStmt>(Only->GetClauses()[0])) != nullptr);
		REQUIRE((AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCDefaultStmt>(Ordered->GetClauses()[0])) != nullptr);
		CHECK(AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCBreakStmt>(Ordered->GetClauses()[0]->GetStatements()[0])->GetTarget() == Ordered);
		CHECK(Run.Session->VerifyAST());
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesControlFlow.SwitchRejectsDuplicateLabelsBareFallthroughAndUnscopedDeclarations", "[Sema][BodiesControlFlow]")
{
		for (const TCHAR* Clauses :
			{TEXT("case 1: break; case 1: break;"),
			 TEXT("case 1: fallthrough;"),
			 TEXT("case 1: int Local = 0; break;"),
			 TEXT("default: break; default: break;")})
		{
			FSessionRun Run({{TEXT("InvalidSwitch.as"),
				FString::Printf(TEXT("int F(int Value) { switch (Value) { %s } return Value; }"), Clauses)}});
			CHECK(Run.ResolveDeclarations());
			CHECK_FALSE(Run.Session->AnalyzeBodies(1));
			CHECK(Run.BodyFragment(TEXT("F"))->HasErrors());
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesControlFlow.ContinueSkipsSwitchAndTargetsTheNearestLoop", "[Sema][BodiesControlFlow]")
{
		FSessionRun Run({{TEXT("NestedControl.as"),
			TEXT("int F(int Value) { while (true) { switch (Value) { case 0: continue; default: break; } break; } return Value; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* While = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCWhileStmt>(BodyOf(Run, TEXT("F"))->GetStatements()[0]);
		auto* WhileBody = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(While->GetBody());
		auto* Switch = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCSwitchStmt>(WhileBody->GetStatements()[0]);
		auto* Continue = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCContinueStmt>(Switch->GetClauses()[0]->GetStatements()[0]);
		auto* SwitchBreak = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCBreakStmt>(Switch->GetClauses()[1]->GetStatements()[0]);
		auto* LoopBreak = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCBreakStmt>(WhileBody->GetStatements()[1]);
		CHECK(Continue->GetTarget() == While);
		CHECK(SwitchBreak->GetTarget() == Switch);
		CHECK(LoopBreak->GetTarget() == While);
		CHECK(Run.Session->VerifyAST());
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesControlFlow.ForeachOwnsVariablesAndAuthenticatesTheSelectedProtocol", "[Sema][BodiesControlFlow]")
{
		FSessionRun Run({{TEXT("Foreach.as"), TEXT(
			"class Range { int opForBegin() const; bool opForEnd(int Iterator) const; "
			"void opForNext(int Iterator) const; int opForValue(int Iterator) const; } "
			"int F(Range Values) { int Sum = 0; for (auto Value : Values) { Sum += Value; } return Sum; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Foreach = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCForeachStmt>(BodyOf(Run, TEXT("F"))->GetStatements()[1]);
		REQUIRE((Foreach->GetValueStatement()) != nullptr);
		CHECK(Foreach->GetValueStatement()->GetDeclaration()->GetResolvedQualType().IsValid());
		const AS_NAMESPACE_QUALIFIER asSForeachProtocol& Protocol = Foreach->GetProtocol();
		CHECK((Protocol.BeginFunction->GetName()) == (FString(TEXT("opForBegin"))));
		CHECK((Protocol.EndFunction->GetName()) == (FString(TEXT("opForEnd"))));
		CHECK((Protocol.NextFunction->GetName()) == (FString(TEXT("opForNext"))));
		CHECK((Protocol.ValueFunction->GetName()) == (FString(TEXT("opForValue"))));
		CHECK(Run.Session->VerifyAST());
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesControlFlow.ForeachHandleConstAdditionAnalyzesAndVerifies", "[Sema][BodiesControlFlow]")
{
		FSessionRun Run({{TEXT("ForeachConstHandle.as"), TEXT(
			"class Item {} class Range { int opForBegin() const; bool opForEnd(int I) const; "
			"void opForNext(int I) const; Item@ opForValue(int I) const; } "
			"void F(Range Items) { for (const Item@ Value : Items) {} }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		{
			INFO(TCHAR_TO_UTF8(*FString(Run.Session->GetVerificationError())));
			CHECK(Run.Session->VerifyAST());
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesControlFlow.ForeachHandleConstRemovalFailsDuringAnalysis", "[Sema][BodiesControlFlow]")
{
		FSessionRun Run({{TEXT("ForeachConstRemoval.as"), TEXT(
			"class Item {} class Range { int opForBegin() const; bool opForEnd(int I) const; "
			"void opForNext(int I) const; const Item@ opForValue(int I) const; } "
			"void F(Range Items) { for (Item@ Value : Items) {} }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK_FALSE(Run.Session->AnalyzeBodies(1));
		CHECK(Run.BodyFragment(TEXT("F"))->HasErrors());
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesControlFlow.ForeachRejectsIncompleteOrMismatchedProtocols", "[Sema][BodiesControlFlow]")
{
		for (const TCHAR* Members :
			{TEXT("int opForBegin() const; bool opForEnd(int I) const; void opForNext(int I) const;"),
			 TEXT("int opForBegin() const; int opForEnd(int I) const; void opForNext(int I) const; int opForValue(int I) const;")})
		{
			FSessionRun Run({{TEXT("InvalidForeach.as"), FString::Printf(TEXT(
				"class Range { %s } int F(Range Values) { for (auto Value : Values) { break; } return 0; }"), Members)}});
			CHECK(Run.ResolveDeclarations());
			CHECK_FALSE(Run.Session->AnalyzeBodies(1));
			CHECK(Run.BodyFragment(TEXT("F"))->HasErrors());
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesControlFlow.ForeachIterationLocalsAreDestroyedOnContinueAndBreak", "[Sema][BodiesControlFlow]")
{
		FSessionRun Run({{TEXT("ForeachLifetime.as"), TEXT(
			"class Item {} class Range { int opForBegin() const; bool opForEnd(int Iterator) const; "
			"void opForNext(int Iterator) const; Item opForValue(int Iterator) const; } "
			"int F(Range Values) { for (auto Value : Values) { if (true) continue; break; } return 0; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		const AS_NAMESPACE_QUALIFIER asCBodyFragment* Fragment = Run.BodyFragment(TEXT("F"));
		REQUIRE((Fragment) != nullptr);
		const auto Constructed = Fragment->GetLifetimePlan().GetConstructedLocals();
		REQUIRE((Constructed.Num()) == (1));
		const auto Exits = Fragment->GetLifetimePlan().GetExitCleanups();
		CHECK(Exits.Num() >= 3);
		REQUIRE((Exits[0].Obligations.Num()) == (1));
		CHECK((Exits[0].Obligations[0].StableLocalKey) == (Constructed[0].StableLocalKey));
		REQUIRE((Exits[1].Obligations.Num()) == (1));
		CHECK((Exits[1].Obligations[0].StableLocalKey) == (Constructed[0].StableLocalKey));
		CHECK(Run.Session->VerifyAST());
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesControlFlow.ForeachIsIdentifierAndLegacyFormsFail", "[Sema][BodiesControlFlow]")
{
		{
			FSessionRun Run({{TEXT("ForeachIdentifier.as"), TEXT(
				"int F() { int foreach = 1; foreach += 2; return foreach; }")}});
			CHECK(Run.ResolveDeclarations());
			CHECK(Run.Session->AnalyzeBodies(1));
			CHECK_FALSE(Run.BodyFragment(TEXT("F"))->HasErrors());
			CHECK(Run.Session->VerifyAST());
		}
		{
			FSessionRun Run({{TEXT("ForeachKeywordRejected.as"), TEXT(
				"class Range { int opForBegin() const; bool opForEnd(int I) const; "
				"void opForNext(int I) const; int opForValue(int I) const; } "
				"int F(Range Values) { foreach (auto Value : Values) {} return 0; }")}});
			CHECK(Run.ResolveDeclarations());
			CHECK_FALSE(Run.Session->AnalyzeBodies(1));
			CHECK(Run.BodyFragment(TEXT("F"))->HasErrors());
		}
		{
			FSessionRun Run({{TEXT("DualVarRangeForRejected.as"), TEXT(
				"class Range { int opForBegin() const; bool opForEnd(int I) const; "
				"void opForNext(int I) const; int opForValue(int I) const; } "
				"int F(Range Values) { for (auto Key, auto Value : Values) {} return 0; }")}});
			CHECK(Run.ResolveDeclarations());
			CHECK_FALSE(Run.Session->AnalyzeBodies(1));
			CHECK(Run.BodyFragment(TEXT("F"))->HasErrors());
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesControlFlow.BreakOutsideLoopOrSwitchRejects", "[Sema][BodiesControlFlow]")
{
		FSessionRun Run({{TEXT("BreakRej.as"), TEXT("int F(){ break; return 0; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK_FALSE(Run.Session->AnalyzeBodies(1));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesControlFlow.ContinueOutsideLoopRejects", "[Sema][BodiesControlFlow]")
{
		FSessionRun Run({{TEXT("ContinueRej.as"), TEXT("int F(){ continue; return 0; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK_FALSE(Run.Session->AnalyzeBodies(1));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesControlFlow.DuplicateCaseRejects", "[Sema][BodiesControlFlow]")
{
		FSessionRun Run({{TEXT("CaseRej.as"), TEXT("int F(int A){ switch (A) { case 1: return 1; case 1: return 2; } return 0; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK_FALSE(Run.Session->AnalyzeBodies(1));
	}

}
