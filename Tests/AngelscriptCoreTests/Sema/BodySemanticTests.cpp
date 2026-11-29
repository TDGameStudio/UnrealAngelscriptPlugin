#include "TestHarness.h"

#include "NativeEngineTestSupport.h"
#include "frontend/AST/as_ast_cast.h"
#include "frontend/Sema/as_body_fragment.h"
#include "frontend/Compile/as_compilation_session.h"
#include "frontend/Basic/as_identifier_table.h"
#include "frontend/Lexer/as_tokenizer.h"

namespace BodySemanticTests
{
	using FSessionRun = AngelscriptNativeEngineTest::FFrontendSessionRun;

	TEST_CASE("AngelscriptCore.Sema.BodiesCore.DeferredBodyRetainsSelectedConditionalBranch", "[Sema][BodiesCore]")
{
		const FString Source = TEXT(
			"int Selected()\n"
			"{\n"
			"#if FEATURE\n"
			"    return 11;\n"
			"#else\n"
			"    return 22;\n"
			"#endif\n"
			"}\n");
		const TPair<bool, int64> Cases[] = {{true, 11}, {false, 22}};
		for (const auto& Case : Cases)
		{
			FSessionRun Run({{TEXT("ConditionalBody.as"), Source}}, {{TEXT("FEATURE"), Case.Key}});
			CHECK(Run.ResolveDeclarations());
			CHECK(Run.Session->AnalyzeBodies(1));
			auto* Function = Run.Function(TEXT("Selected"));
			REQUIRE((Function) != nullptr);
			auto* Body = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Function->GetBody());
			{
				INFO(TCHAR_TO_UTF8(TEXT("The selected body must not disappear after preprocessing failure.")));
				REQUIRE((Body) != nullptr);
			}
			REQUIRE((Body->GetStatements().Num()) == (1));
			auto* Return = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCReturnStmt>(Body->GetStatements()[0]);
			REQUIRE((Return) != nullptr);
			auto* Value = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(Return->GetValue());
			REQUIRE((Value) != nullptr);
			CHECK((Value->GetValue()) == (Case.Value));
			CHECK((Run.Diagnostics.GetPendingCount()) == (asUINT(0)));
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesCore.DeferredBodyPreservesOuterConditionalContext", "[Sema][BodiesCore]")
{
		FSessionRun Run({{TEXT("OuterConditional.as"), TEXT(
			"#if FEATURE\n"
			"int Selected()\n"
			"{\n"
			"#endif\n"
			"    return 33;\n"
			"#if FEATURE\n"
			"}\n"
			"#endif\n")}}, {{TEXT("FEATURE"), true}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Function = Run.Function(TEXT("Selected"));
		REQUIRE((Function) != nullptr);
		auto* Body = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Function->GetBody());
		REQUIRE((Body) != nullptr);
		REQUIRE((Body->GetStatements().Num()) == (1));
		auto* Return = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCReturnStmt>(Body->GetStatements()[0]);
		REQUIRE((Return) != nullptr);
		auto* Value = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(Return->GetValue());
		REQUIRE((Value) != nullptr);
		CHECK((Value->GetValue()) == (33ll));
		CHECK((Run.Diagnostics.GetPendingCount()) == (asUINT(0)));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesCore.DeferredIdentifiersSurviveCallerOwners", "[Sema][BodiesCore]")
{
		FSessionRun Run({{TEXT("CallerLifetime.as"), TEXT(
			"int Callee() { return 7; }\n"
			"int Caller() { return Callee(); }\n")}});
		// FSessionRun has already destroyed all caller-owned identifier tables.
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Function = Run.Function(TEXT("Caller"));
		REQUIRE((Function) != nullptr);
		auto* Body = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Function->GetBody());
		REQUIRE((Body) != nullptr);
		auto* Return = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCReturnStmt>(Body->GetStatements()[0]);
		REQUIRE((Return) != nullptr);
		auto* Call = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCCallExpr>(Return->GetValue());
		REQUIRE((Call) != nullptr);
		auto* Reference = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCDeclRefExpr>(Call->GetCallee());
		REQUIRE((Reference) != nullptr);
		CHECK(Reference->GetDecl() == Run.Function(TEXT("Callee")));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesCore.DeferredTokensPreserveOriginalUnicodePolicy", "[Sema][BodiesCore]")
{
		FSessionRun Run({{TEXT("UnicodeBody.as"), TEXT(
			"int \u6570\u503c() { return 7; }\n"
			"int Caller() { return \u6570\u503c(); }\n")}}, {},
			AS_NAMESPACE_QUALIFIER asEUnicodeIdentifierPolicy::AllowUnicode);
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Function = Run.Function(TEXT("Caller"));
		REQUIRE((Function) != nullptr);
		auto* Body = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Function->GetBody());
		REQUIRE((Body) != nullptr);
		auto* Return = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCReturnStmt>(Body->GetStatements()[0]);
		REQUIRE((Return) != nullptr);
		auto* Call = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCCallExpr>(Return->GetValue());
		REQUIRE((Call) != nullptr);
		auto* Reference = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCDeclRefExpr>(Call->GetCallee());
		REQUIRE((Reference) != nullptr);
		CHECK(Reference->GetDecl() == Run.Function(TEXT("\u6570\u503c")));
		CHECK((Run.Diagnostics.GetPendingCount()) == (asUINT(0)));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesCore.DeclarationsRemainInspectableBeforeBodyResume", "[Sema][BodiesCore]")
{
		FSessionRun Run({{TEXT("Resume.as"), TEXT("int Value() { return 42; }\n")}});
		CHECK(Run.ResolveDeclarations());
		auto* Function = Run.Function(TEXT("Value"));
		REQUIRE((Function) != nullptr);
		const AS_NAMESPACE_QUALIFIER asSStableKey DeclarationKey = Function->GetStableIdentity();
		const FString DeclarationProjection = Run.Session->SerializeStableProjection();
		CHECK((Function->GetBody()) == nullptr);
		CHECK_FALSE(Run.Session->GetASTContext().IsSealed());
		CHECK_FALSE(Run.Session->AreBodiesAnalyzed());
		CHECK(Run.Session->AnalyzeBodies(1));
		CHECK(Function == Run.Function(TEXT("Value")));
		CHECK(DeclarationKey == Function->GetStableIdentity());
		CHECK((Run.Session->SerializeStableProjection()) == (DeclarationProjection));
		REQUIRE((Function->GetBody()) != nullptr);
		CHECK_FALSE(Run.Session->GetASTContext().IsSealed());
		CHECK(Run.Session->AreBodiesAnalyzed());
		CHECK(Run.Session->VerifyAST());
		CHECK(Run.Session->GetASTContext().IsSealed());
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesCore.RejectedBodyInputMarksOwningFragment", "[Sema][BodiesCore]")
{
		FSessionRun Run({{TEXT("RejectedBody.as"), TEXT("int Value() { return 42; }\n")}});
		CHECK(Run.ResolveDeclarations());
		auto* Function = Run.Function(TEXT("Value"));
		REQUIRE((Function) != nullptr);
		AS_NAMESPACE_QUALIFIER asSDeferredBodyWorkItem Work;
		Work.Function = Function;
		Work.StableFunctionKey = Function->GetStableIdentity();
		Work.BodyRange = Function->GetDeferredBodyRange();
		AS_NAMESPACE_QUALIFIER asCBodyFragment Fragment(MoveTemp(Work));
		AS_NAMESPACE_QUALIFIER asCParser Parser(Run.Session->GetSema());
		AS_NAMESPACE_QUALIFIER asSDirectiveProcessResult InvalidInput;
		CHECK_FALSE(Parser.ParseBody(InvalidInput, Fragment));
		{
			INFO(TCHAR_TO_UTF8(TEXT("A rejected parser input must invalidate its owning body result.")));
			CHECK(Fragment.HasErrors());
		}
		CHECK_FALSE(Fragment.GetStableDiagnostics().IsEmpty());
		CHECK((Fragment.GetBody()) == nullptr);
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesCore.BodyAnalysisRequiresResolvedDeclarations", "[Sema][BodiesCore]")
{
		FSessionRun Run({{TEXT("Body.as"), TEXT("int F() { return 1; }\n")}});
		CHECK_FALSE(Run.Session->AnalyzeBodies(1));
		CHECK((Run.Session->GetPhase()) == (AS_NAMESPACE_QUALIFIER asECompilationPhase::Collecting));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesCore.LaterFileCallResolvesCanonicalDeclaration", "[Sema][BodiesCore]")
{
		FSessionRun Run({
			{TEXT("A.as"), TEXT("int Caller() { return Callee(); }\n")},
			{TEXT("B.as"), TEXT("int Callee() { return 7; }\n")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Body = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Run.Function(TEXT("Caller"))->GetBody());
		auto* Return = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCReturnStmt>(Body->GetStatements()[0]);
		auto* Call = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCCallExpr>(Return->GetValue());
		auto* Callee = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCDeclRefExpr>(Call->GetCallee());
		CHECK(Callee->GetDecl() == Run.Function(TEXT("Callee")));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesCore.MutualRecursionUsesTheFrozenOverloadEnvironment", "[Sema][BodiesCore]")
{
		FSessionRun Run({{TEXT("Mutual.as"), TEXT("int A() { return B(); } int B() { return A(); }\n")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(4));
		auto GetDirectCallee = [](AS_NAMESPACE_QUALIFIER asCFunctionDecl* Function)
		{
			auto* Body = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Function->GetBody());
			auto* Return = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCReturnStmt>(Body->GetStatements()[0]);
			auto* Call = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCallExpr>(Return->GetValue());
			return AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCDeclRefExpr>(Call->GetCallee())->GetDecl();
		};
		CHECK(GetDirectCallee(Run.Function(TEXT("A"))) == Run.Function(TEXT("B")));
		CHECK(GetDirectCallee(Run.Function(TEXT("B"))) == Run.Function(TEXT("A")));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesCore.ConcreteNodesCarryTypeAndValueCategory", "[Sema][BodiesCore]")
{
		FSessionRun Run({{TEXT("Literal.as"), TEXT("int Value() { return 42; }\n")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Body = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Run.Function(TEXT("Value"))->GetBody());
		auto* Return = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCReturnStmt>(Body->GetStatements()[0]);
		auto* Literal = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(Return->GetValue());
		CHECK((Body && Return && Literal));
		CHECK((Literal->GetValue()) == (42ll));
		CHECK((Literal->GetValueCategory()) == (AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue));
		CHECK(Literal->GetExpressionType() != nullptr);
		CHECK((Literal->GetExpressionType()->GetKind()) == (AS_NAMESPACE_QUALIFIER asETypeKind::Builtin));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesCore.OverloadConversionIsAnExplicitTypedNode", "[Sema][BodiesCore]")
{
		// This scenario proves an int-to-Float32 conversion, independently of
		// the TypeContext's configured width for the authored float alias.
		FSessionRun Run({{TEXT("Convert.as"), TEXT("float32 Target(float32 X); float32 Caller() { return Target(1); }\n")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Body = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Run.Function(TEXT("Caller"))->GetBody());
		auto* Return = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCReturnStmt>(Body->GetStatements()[0]);
		auto* Call = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCallExpr>(Return->GetValue());
		auto* Conversion = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCImplicitCastExpr>(Call->GetArguments()[0]);
		CHECK(Conversion != nullptr);
		CHECK((Conversion->GetConversionKind()) == (AS_NAMESPACE_QUALIFIER asEImplicitConversionKind::Numeric));
		CHECK((AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCBuiltinType>(Conversion->GetExpressionType())->GetPrimitive()) == (AS_NAMESPACE_QUALIFIER asEPrimitiveType::Float32));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesCore.ExplicitASTVerificationRejectsSubsequentMutation", "[Sema][BodiesCore]")
{
		FSessionRun Run({{TEXT("Frozen.as"), TEXT("int F() { return 1; }\n")}});
		CHECK(Run.ResolveDeclarations());
		AS_NAMESPACE_QUALIFIER asCFunctionDecl* Function = Run.Function(TEXT("F"));
		CHECK(Run.Session->AnalyzeBodies(1));
		CHECK((Run.Session->GetPhase()) == (AS_NAMESPACE_QUALIFIER asECompilationPhase::BodiesAnalyzed));
		CHECK_FALSE(Run.Session->GetASTContext().IsSealed());
		CHECK(Run.Session->VerifyAST());
		CHECK((Run.Session->GetPhase()) == (AS_NAMESPACE_QUALIFIER asECompilationPhase::ASTVerified));
		CHECK(Run.Session->GetASTContext().IsSealed());
		CHECK_FALSE(Function->SetStableIdentity(Function->GetStableIdentity()));
	}

			static AS_NAMESPACE_QUALIFIER asCCompoundStmt* FunctionBody(const FSessionRun& Run)
		{
			return AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Run.Function(TEXT("F"))->GetBody());
		}
		static AS_NAMESPACE_QUALIFIER asCExpr* ReturnValue(const FSessionRun& Run)
		{
			return AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCReturnStmt>(FunctionBody(Run)->GetStatements().Last())->GetValue();
		}

	TEST_CASE("AngelscriptCore.Sema.BodiesExpressions.MultiplicationBindsInsideAdditionWithExactOperatorRange", "[Sema][BodiesExpressions]")
{
		const FString Source = TEXT("int F() { return 1 + 2 * 3; }");
		FSessionRun Run({{TEXT("Precedence.as"), Source}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Add = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCBinaryOperator>(ReturnValue(Run));
		REQUIRE((Add) != nullptr);
		CHECK((Add->GetOperator()) == (AS_NAMESPACE_QUALIFIER asEBinaryOperator::Add));
		auto* Multiply = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCBinaryOperator>(Add->GetRight());
		REQUIRE((Multiply) != nullptr);
		CHECK((Multiply->GetOperator()) == (AS_NAMESPACE_QUALIFIER asEBinaryOperator::Multiply));
		CHECK((AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(Multiply->GetLeft())->GetValue()) == (2ll));
		CHECK((Add->GetOperatorRange().Begin.ByteOffset) == (static_cast<asUINT>(Source.Find(TEXT("+")))));
		CHECK((Add->GetOperatorRange().Length()) == (asUINT(1)));
		CHECK(Run.Session->VerifyAST());
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesExpressions.ArithmeticAndPowerRemainLeftAssociative", "[Sema][BodiesExpressions]")
{
		for (const TCHAR* Expression : {TEXT("8 - 3 - 1"), TEXT("2 ** 3 ** 2")})
		{
			FSessionRun Run({{TEXT("Associativity.as"), FString::Printf(TEXT("int F() { return %s; }"), Expression)}});
			CHECK(Run.ResolveDeclarations());
			CHECK(Run.Session->AnalyzeBodies(1));
			auto* Outer = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCBinaryOperator>(ReturnValue(Run));
			REQUIRE((Outer) != nullptr);
			auto* Inner = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCBinaryOperator>(Outer->GetLeft());
			{
				INFO(TCHAR_TO_UTF8(TEXT("The left tree catches a right-associative power regression.")));
				REQUIRE((Inner) != nullptr);
			}
			CHECK((Inner->GetOperator()) == (Outer->GetOperator()));
			REQUIRE((AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(Outer->GetRight())) != nullptr);
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesExpressions.AngelScriptBitwisePrecedenceIsNotCppPrecedence", "[Sema][BodiesExpressions]")
{
		FSessionRun Run({{TEXT("ASPrecedence.as"), TEXT("bool F() { return 1 | 2 == 3; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Equal = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCBinaryOperator>(ReturnValue(Run));
		REQUIRE((Equal) != nullptr);
		CHECK((Equal->GetOperator()) == (AS_NAMESPACE_QUALIFIER asEBinaryOperator::Equal));
		CHECK((AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCBinaryOperator>(Equal->GetLeft())->GetOperator()) == (AS_NAMESPACE_QUALIFIER asEBinaryOperator::BitwiseOr));
		CHECK((AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCBuiltinType>(Equal->GetExpressionType())->GetPrimitive()) == (AS_NAMESPACE_QUALIFIER asEPrimitiveType::Bool));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesExpressions.AssignmentIsRightAssociativeAndRetainsLvalue", "[Sema][BodiesExpressions]")
{
		FSessionRun Run({{TEXT("Assignment.as"), TEXT("int F() { int A; int B; A = B = 3; return A; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Assign = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCBinaryOperator>(FunctionBody(Run)->GetStatements()[2]);
		auto* RightAssign = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCBinaryOperator>(Assign->GetRight());
		REQUIRE((RightAssign) != nullptr);
		CHECK((RightAssign->GetOperator()) == (AS_NAMESPACE_QUALIFIER asEBinaryOperator::Assign));
		CHECK((Assign->GetValueCategory()) == (AS_NAMESPACE_QUALIFIER asEValueCategory::LValue));
		auto* B = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCDeclStmt>(FunctionBody(Run)->GetStatements()[1])->GetDeclaration();
		CHECK(AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCDeclRefExpr>(RightAssign->GetLeft())->GetDecl() == B);
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesExpressions.ConditionalNestingIsRightAssociativeAndTyped", "[Sema][BodiesExpressions]")
{
		FSessionRun Run({{TEXT("Conditional.as"), TEXT("int F() { return true ? 1 : false ? 2 : 3; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Outer = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCConditionalOperator>(ReturnValue(Run));
		REQUIRE((Outer) != nullptr);
		CHECK(AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCBooleanLiteral>(Outer->GetCondition())->GetValue());
		auto* Inner = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCConditionalOperator>(Outer->GetFalseExpr());
		REQUIRE((Inner) != nullptr);
		CHECK_FALSE(AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCBooleanLiteral>(Inner->GetCondition())->GetValue());
		CHECK((AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(Inner->GetFalseExpr())->GetValue()) == (3ll));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesExpressions.ConditionalBetweenHandlesKeepsHandleQualifiers", "[Sema][BodiesExpressions]")
{
		FSessionRun Run({{TEXT("HandleConditional.as"), TEXT(
			"class Item {} Item@ F(bool Pick, Item@ A, Item@ B) { return Pick ? A : B; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Conditional = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCConditionalOperator>(ReturnValue(Run));
		REQUIRE((Conditional) != nullptr);
		CHECK(Conditional->GetExpressionQualType().IsHandle());
		{
			INFO(TCHAR_TO_UTF8(*FString(Run.Session->GetVerificationError())));
			CHECK(Run.Session->VerifyAST());
		}
		FSessionRun ConstWiden({{TEXT("ConstHandleConditional.as"), TEXT(
			"class Item {} const Item@ F(bool Pick, Item@ A, const Item@ B) { return Pick ? A : B; }")}});
		CHECK(ConstWiden.ResolveDeclarations());
		CHECK(ConstWiden.Session->AnalyzeBodies(1));
		{
			INFO(TCHAR_TO_UTF8(*FString(ConstWiden.Session->GetVerificationError())));
			CHECK(ConstWiden.Session->VerifyAST());
		}
		FSessionRun ConstRemoval({{TEXT("ConstHandleConditionalRemoval.as"), TEXT(
			"class Item {} Item@ F(bool Pick, const Item@ A, const Item@ B) { return Pick ? A : B; }")}});
		CHECK(ConstRemoval.ResolveDeclarations());
		CHECK_FALSE(ConstRemoval.Session->AnalyzeBodies(1));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesExpressions.ParenthesesAndPrefixPostfixAreDistinctTypedNodes", "[Sema][BodiesExpressions]")
{
		FSessionRun Run({{TEXT("Unary.as"), TEXT("int F() { int A = 1; ++A; A++; return -(A + 2); }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Prefix = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCUnaryOperator>(FunctionBody(Run)->GetStatements()[1]);
		auto* Postfix = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCUnaryOperator>(FunctionBody(Run)->GetStatements()[2]);
		CHECK((Prefix->GetOperator()) == (AS_NAMESPACE_QUALIFIER asEUnaryOperator::PreIncrement));
		CHECK((Prefix->GetValueCategory()) == (AS_NAMESPACE_QUALIFIER asEValueCategory::LValue));
		CHECK((Postfix->GetOperator()) == (AS_NAMESPACE_QUALIFIER asEUnaryOperator::PostIncrement));
		CHECK((Postfix->GetValueCategory()) == (AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue));
		auto* Minus = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCUnaryOperator>(ReturnValue(Run));
		auto* Paren = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCParenExpr>(Minus->GetOperand());
		REQUIRE((Paren) != nullptr);
		REQUIRE((AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCBinaryOperator>(Paren->GetSubExpr())) != nullptr);
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesExpressions.StrictIntegerRadicesAndWidthsPreserveValues", "[Sema][BodiesExpressions]")
{
		struct FCase { const TCHAR* Literal; const TCHAR* Type; AS_NAMESPACE_QUALIFIER asEPrimitiveType Primitive; uint64 Value; };
		const FCase Cases[] = {
			{TEXT("2147483647"), TEXT("int"), AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32, 2147483647ull},
			{TEXT("2147483648"), TEXT("int64"), AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int64, 2147483648ull},
			{TEXT("18446744073709551615"), TEXT("uint64"), AS_NAMESPACE_QUALIFIER asEPrimitiveType::UInt64, MAX_uint64},
			{TEXT("0x2A"), TEXT("uint"), AS_NAMESPACE_QUALIFIER asEPrimitiveType::UInt32, 42},
			{TEXT("0b101010"), TEXT("uint"), AS_NAMESPACE_QUALIFIER asEPrimitiveType::UInt32, 42},
			{TEXT("0o52"), TEXT("uint"), AS_NAMESPACE_QUALIFIER asEPrimitiveType::UInt32, 42},
			{TEXT("0d42"), TEXT("uint"), AS_NAMESPACE_QUALIFIER asEPrimitiveType::UInt32, 42},
			{TEXT("0x100000000"), TEXT("uint64"), AS_NAMESPACE_QUALIFIER asEPrimitiveType::UInt64, 4294967296ull}
		};
		for (const FCase& Case : Cases)
		{
			FSessionRun Run({{TEXT("Integer.as"), FString::Printf(TEXT("%s F() { return %s; }"), Case.Type, Case.Literal)}});
			CHECK(Run.ResolveDeclarations());
			CHECK(Run.Session->AnalyzeBodies(1));
			auto* Literal = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(ReturnValue(Run));
			REQUIRE((Literal) != nullptr);
			CHECK((Literal->GetUnsignedValue()) == (Case.Value));
			CHECK((AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCBuiltinType>(Literal->GetExpressionType())->GetPrimitive()) == (Case.Primitive));
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesExpressions.DecimalExponentAndFloatSuffixPreserveFloatingCategory", "[Sema][BodiesExpressions]")
{
		struct FCase { const TCHAR* Literal; const TCHAR* Type; AS_NAMESPACE_QUALIFIER asEPrimitiveType Primitive; double Value; };
		const FCase Cases[] = {
			{TEXT(".5"), TEXT("float64"), AS_NAMESPACE_QUALIFIER asEPrimitiveType::Float64, 0.5},
			{TEXT("1."), TEXT("float64"), AS_NAMESPACE_QUALIFIER asEPrimitiveType::Float64, 1.0},
			{TEXT("2.5e-1"), TEXT("float64"), AS_NAMESPACE_QUALIFIER asEPrimitiveType::Float64, 0.25},
			{TEXT("1e+2f"), TEXT("float32"), AS_NAMESPACE_QUALIFIER asEPrimitiveType::Float32, 100.0}
		};
		for (const FCase& Case : Cases)
		{
			FSessionRun Run({{TEXT("Floating.as"), FString::Printf(TEXT("%s F() { return %s; }"), Case.Type, Case.Literal)}});
			CHECK(Run.ResolveDeclarations());
			CHECK(Run.Session->AnalyzeBodies(1));
			auto* Literal = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCFloatingLiteral>(ReturnValue(Run));
			REQUIRE((Literal) != nullptr);
			// These fixtures are exactly representable; verify decoding without a tolerance.
			CHECK(Case.Value == Literal->GetValue());
			CHECK((AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCBuiltinType>(Literal->GetExpressionType())->GetPrimitive()) == (Case.Primitive));
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesExpressions.MalformedAndOverflowingNumbersDiagnoseWithoutLosingLaterReturn", "[Sema][BodiesExpressions]")
{
		for (const TCHAR* Literal : {TEXT("123abc"), TEXT("0b102"), TEXT("0x"), TEXT("1e+"), TEXT("1.2.3"),
			TEXT("18446744073709551616"), TEXT("1e999"), TEXT("1e99f"), TEXT("1_0"), TEXT("42u")})
		{
			FSessionRun Run({{TEXT("InvalidLiteral.as"), FString::Printf(TEXT("int F() { %s; return 7; }"), Literal)}});
			CHECK(Run.ResolveDeclarations());
			CHECK_FALSE(Run.Session->AnalyzeBodies(1));
			CHECK(Run.Session->SerializeStableBodyDiagnostics().Contains(TEXT("invalid-numeric-literal")));
			CHECK((AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(ReturnValue(Run))->GetValue()) == (7ll));
			CHECK_FALSE(Run.Session->VerifyAST());
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesExpressions.NumericCommonTypeCreatesExplicitConversions", "[Sema][BodiesExpressions]")
{
		FSessionRun Run({{TEXT("Promotion.as"), TEXT("float64 F() { return 1 + 2.5; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Add = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCBinaryOperator>(ReturnValue(Run));
		auto* Converted = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCImplicitCastExpr>(Add->GetLeft());
		REQUIRE((Converted) != nullptr);
		CHECK((Converted->GetConversionKind()) == (AS_NAMESPACE_QUALIFIER asEImplicitConversionKind::Numeric));
		CHECK((AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCBuiltinType>(Add->GetExpressionType())->GetPrimitive()) == (AS_NAMESPACE_QUALIFIER asEPrimitiveType::Float64));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesExpressions.ReadonlyAndRvalueMutationAreRejected", "[Sema][BodiesExpressions]")
{
		for (const TCHAR* Statement : {TEXT("const int A = 1; A = 2;"), TEXT("const int A = 1; (A)++;"), TEXT("1 = 2;"), TEXT("++1;")})
		{
			FSessionRun Run({{TEXT("Readonly.as"), FString::Printf(TEXT("int F() { %s return 7; }"), Statement)}});
			CHECK(Run.ResolveDeclarations());
			CHECK_FALSE(Run.Session->AnalyzeBodies(1));
			CHECK(Run.Session->SerializeStableBodyDiagnostics().Contains(TEXT("modifiable-lvalue")));
			CHECK((AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(ReturnValue(Run))->GetValue()) == (7ll));
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesExpressions.BooleanAndIntegralOperatorsRejectUnrelatedTypes", "[Sema][BodiesExpressions]")
{
		for (const TCHAR* Expression : {TEXT("1 && 2"), TEXT("~1.5"), TEXT("1.5 << 2"), TEXT("true + false"), TEXT("1 ? 2 : 3")})
		{
			FSessionRun Run({{TEXT("OperatorTypes.as"), FString::Printf(TEXT("void F() { %s; }"), Expression)}});
			CHECK(Run.ResolveDeclarations());
			CHECK_FALSE(Run.Session->AnalyzeBodies(1));
			CHECK(Run.BodyFragment(TEXT("F"))->HasErrors());
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesExpressions.OutArgumentsRequireExactModifiableStorage", "[Sema][BodiesExpressions]")
{
		FSessionRun Valid({{TEXT("Out.as"), TEXT("void Fill(int&out X); void F() { int A; Fill(A); }")}});
		CHECK(Valid.ResolveDeclarations());
		CHECK(Valid.Session->AnalyzeBodies(1));
		for (const TCHAR* Argument : {TEXT("1"), TEXT("1.5")})
		{
			FSessionRun Invalid({{TEXT("OutInvalid.as"), FString::Printf(TEXT("void Fill(int&out X); void F() { Fill(%s); }"), Argument)}});
			CHECK(Invalid.ResolveDeclarations());
			CHECK_FALSE(Invalid.Session->AnalyzeBodies(1));
			CHECK(Invalid.Session->SerializeStableBodyDiagnostics().Contains(TEXT("unresolved-call:Fill")));
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesExpressions.ReturnTypeContractRejectsMissingVoidAndBooleanMismatches", "[Sema][BodiesExpressions]")
{
		for (const TCHAR* Source : {TEXT("int F() { return; }"), TEXT("void F() { return 1; }"), TEXT("int F() { return true; }")})
		{
			FSessionRun Run({{TEXT("ReturnType.as"), Source}});
			CHECK(Run.ResolveDeclarations());
			CHECK_FALSE(Run.Session->AnalyzeBodies(1));
			CHECK(Run.Session->SerializeStableBodyDiagnostics().Contains(TEXT("incompatible-return-value")));
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesExpressions.ArgumentTrailingCommaAndExcessiveDepthRecover", "[Sema][BodiesExpressions]")
{
		FSessionRun Trailing({{TEXT("Trailing.as"), TEXT("int G(int X); int F() { G(1,); return 7; }")}});
		CHECK(Trailing.ResolveDeclarations());
		CHECK_FALSE(Trailing.Session->AnalyzeBodies(1));
		CHECK(Trailing.Session->SerializeStableBodyDiagnostics().Contains(TEXT("call-trailing-comma")));
		FString Source = TEXT("int F() { ");
		for (int32 Index = 0; Index < 300; ++Index) Source += TEXT("!");
		Source += TEXT("true; return 7; }");
		FSessionRun Deep({{TEXT("Depth.as"), Source}});
		CHECK(Deep.ResolveDeclarations());
		CHECK_FALSE(Deep.Session->AnalyzeBodies(1));
		CHECK(Deep.Session->SerializeStableBodyDiagnostics().Contains(TEXT("expression-depth-limit")));
		CHECK((AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(ReturnValue(Deep))->GetValue()) == (7ll));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesStructuredControlFlow.ForOwnsTypedInitConditionIncrementAndContinueTarget", "[Sema][BodiesStructuredControlFlow]")
{
		FSessionRun Run({{TEXT("For.as"), TEXT("int F() { int Sum = 0; for (int I = 0; I < 3; ++I) { Sum += I; continue; } return Sum; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(4));
		auto* Body = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Run.Function(TEXT("F"))->GetBody());
		auto* For = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCForStmt>(Body->GetStatements()[1]);
		REQUIRE((For) != nullptr);
		REQUIRE((For->GetInitializers().Num()) == (1));
		auto* Init = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCDeclStmt>(For->GetInitializers()[0]);
		auto* Condition = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCBinaryOperator>(For->GetCondition());
		CHECK((Condition->GetOperator()) == (AS_NAMESPACE_QUALIFIER asEBinaryOperator::Less));
		CHECK(AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCDeclRefExpr>(Condition->GetLeft())->GetDecl() == Init->GetDeclaration());
		REQUIRE((For->GetIncrements().Num()) == (1));
		CHECK((AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCUnaryOperator>(For->GetIncrements()[0])->GetOperator()) == (AS_NAMESPACE_QUALIFIER asEUnaryOperator::PreIncrement));
		auto* LoopBody = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(For->GetBody());
		CHECK(AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCContinueStmt>(LoopBody->GetStatements()[1])->GetTarget() == For);
		CHECK(Run.Session->VerifyAST());
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesStructuredControlFlow.DoAndEmptyForHaveExplicitBodiesAndTypedBreakTargets", "[Sema][BodiesStructuredControlFlow]")
{
		FSessionRun Run({{TEXT("Do.as"), TEXT("void F() { do { break; } while(false); for (;;) ; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Body = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Run.Function(TEXT("F"))->GetBody());
		auto* Do = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCDoStmt>(Body->GetStatements()[0]);
		REQUIRE((Do) != nullptr);
		CHECK_FALSE(AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCBooleanLiteral>(Do->GetCondition())->GetValue());
		auto* DoBody = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Do->GetBody());
		CHECK(AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCBreakStmt>(DoBody->GetStatements()[0])->GetTarget() == Do);
		auto* For = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCForStmt>(Body->GetStatements()[1]);
		REQUIRE((For->GetInitializers().Num()) == (0));
		CHECK((For->GetCondition()) == nullptr);
		REQUIRE((For->GetIncrements().Num()) == (0));
		REQUIRE((AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCNullStmt>(AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(For->GetBody())->GetStatements()[0])) != nullptr);
		CHECK(Run.Session->VerifyAST());
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesStructuredControlFlow.DanglingElseBindsNearestIf", "[Sema][BodiesStructuredControlFlow]")
{
		FSessionRun Run({{TEXT("If.as"), TEXT("int F(bool A, bool B) { if(A) if(B) return 1; else return 2; return 3; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Body = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Run.Function(TEXT("F"))->GetBody());
		auto* Outer = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCIfStmt>(Body->GetStatements()[0]);
		CHECK((Outer->GetElse()) == nullptr);
		auto* ThenScope = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Outer->GetThen());
		auto* Inner = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCIfStmt>(ThenScope->GetStatements()[0]);
		REQUIRE((Inner->GetElse()) != nullptr);
		CHECK(Run.Session->VerifyAST());
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesStructuredControlFlow.LoopAndBranchLocalsDoNotLeakToEnclosingScope", "[Sema][BodiesStructuredControlFlow]")
{
		for (const TCHAR* Statement : {TEXT("for (int I = 0; I < 1; ++I) ;"), TEXT("if(true) int I = 0;")})
		{
			FSessionRun Run({{TEXT("Scope.as"), FString::Printf(TEXT("int F() { %s return I; }"), Statement)}});
			CHECK(Run.ResolveDeclarations());
			CHECK_FALSE(Run.Session->AnalyzeBodies(1));
			CHECK(Run.Session->SerializeStableBodyDiagnostics().Contains(TEXT("unresolved-reference:I")));
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesStructuredControlFlow.InnerLocalShadowsParameterAndDuplicateLocalIsRejected", "[Sema][BodiesStructuredControlFlow]")
{
		FSessionRun Run({{TEXT("Shadow.as"), TEXT("int F(int X) { { int X = 3; return X; } return X; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Body = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Run.Function(TEXT("F"))->GetBody());
		auto* Inner = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Body->GetStatements()[0]);
		auto* Local = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCDeclStmt>(Inner->GetStatements()[0])->GetDeclaration();
		auto* InnerRef = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCDeclRefExpr>(AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCReturnStmt>(Inner->GetStatements()[1])->GetValue());
		auto* OuterRef = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCDeclRefExpr>(AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCReturnStmt>(Body->GetStatements()[1])->GetValue());
		CHECK(InnerRef->GetDecl() == Local);
		CHECK(OuterRef->GetDecl() == Run.Function(TEXT("F"))->GetParameters()[0]);
		FSessionRun Duplicate({{TEXT("Duplicate.as"), TEXT("void F() { int X; int X; }")}});
		CHECK(Duplicate.ResolveDeclarations());
		CHECK_FALSE(Duplicate.Session->AnalyzeBodies(1));
		CHECK(Duplicate.Session->SerializeStableBodyDiagnostics().Contains(TEXT("duplicate-local:X")));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesStructuredControlFlow.ContinuePreservesForInitializerButBreakDestroysIt", "[Sema][BodiesStructuredControlFlow]")
{
		FSessionRun Run({{TEXT("ForLifetime.as"), TEXT("class Owned {}; void F() { for(Owned Init; true;) { Owned Body; if(true) continue; break; } }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		const auto Exits = Run.BodyFragment(TEXT("F"))->GetLifetimePlan().GetExitCleanups();
		REQUIRE((Exits.Num()) == (2));
		CHECK((Exits[0].Exit->GetKind()) == (AS_NAMESPACE_QUALIFIER asEStmtKind::Continue));
		REQUIRE((Exits[0].Obligations.Num()) == (1));
		CHECK(Exits[0].Obligations[0].StableLocalKey.Contains(TEXT(":Body")));
		CHECK((Exits[1].Exit->GetKind()) == (AS_NAMESPACE_QUALIFIER asEStmtKind::Break));
		REQUIRE((Exits[1].Obligations.Num()) == (2));
		CHECK(Exits[1].Obligations[0].StableLocalKey.Contains(TEXT(":Body")));
		CHECK(Exits[1].Obligations[1].StableLocalKey.Contains(TEXT(":Init")));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesStructuredControlFlow.NumericConditionsAreRejectedRatherThanImplicitlyBoolified", "[Sema][BodiesStructuredControlFlow]")
{
		for (const TCHAR* Statement : {TEXT("if(1) ;"), TEXT("while(1) ;"), TEXT("for(;1;) ;"), TEXT("do ; while(1);")})
		{
			FSessionRun Run({{TEXT("Condition.as"), FString::Printf(TEXT("void F() { %s }"), Statement)}});
			CHECK(Run.ResolveDeclarations());
			CHECK_FALSE(Run.Session->AnalyzeBodies(1));
			CHECK(Run.Session->SerializeStableBodyDiagnostics().Contains(TEXT("condition-requires-bool")));
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesStructuredControlFlow.LocalInitializerConvertsButIncompatibleInitializerFails", "[Sema][BodiesStructuredControlFlow]")
{
		FSessionRun Run({{TEXT("Init.as"), TEXT("void F() { float32 X = 3; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Body = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Run.Function(TEXT("F"))->GetBody());
		auto* Init = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCDeclStmt>(Body->GetStatements()[0])->GetInitializer();
		REQUIRE((AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCImplicitCastExpr>(Init)) != nullptr);
		CHECK((AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCBuiltinType>(Init->GetExpressionType())->GetPrimitive()) == (AS_NAMESPACE_QUALIFIER asEPrimitiveType::Float32));
		FSessionRun Invalid({{TEXT("InitInvalid.as"), TEXT("void F() { bool X = 3; }")}});
		CHECK(Invalid.ResolveDeclarations());
		CHECK_FALSE(Invalid.Session->AnalyzeBodies(1));
	}

			static AS_NAMESPACE_QUALIFIER asCCompoundStmt* Body(const FSessionRun& Run)
		{
			return AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Run.Function(TEXT("F"))->GetBody());
		}
		static AS_NAMESPACE_QUALIFIER asCExpr* Returned(const FSessionRun& Run)
		{
			return AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCReturnStmt>(Body(Run)->GetStatements().Last())->GetValue();
		}

	TEST_CASE("AngelscriptCore.Sema.BodiesPostfix.MemberChainResolvesEachActualDeclaration", "[Sema][BodiesPostfix]")
{
		FSessionRun Run({{TEXT("Members.as"), TEXT("class Leaf { int Value; } class Root { Leaf Child; } int F(Root Obj) { return Obj.Child.Value; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Value = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCMemberExpr>(Returned(Run));
		REQUIRE((Value) != nullptr);
		CHECK((Value->GetMember()->GetName()) == (FString(TEXT("Value"))));
		auto* Child = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCMemberExpr>(Value->GetBase());
		REQUIRE((Child) != nullptr);
		CHECK((Child->GetMember()->GetName()) == (FString(TEXT("Child"))));
		CHECK((Value->GetValueCategory()) == (AS_NAMESPACE_QUALIFIER asEValueCategory::LValue));
		CHECK(Run.Session->VerifyAST());
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesPostfix.MemberCallUsesTypedReceiverAndSelectedOverload", "[Sema][BodiesPostfix]")
{
		FSessionRun Run({{TEXT("Methods.as"), TEXT("class Item { int Read(int X); float64 Read(float64 X); } int F(Item Obj) { return Obj.Read(3); }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Call = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCallExpr>(Returned(Run));
		auto* Member = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCMemberExpr>(Call->GetCallee());
		REQUIRE((Member) != nullptr);
		auto* Method = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCFunctionDecl>(Member->GetMember());
		CHECK((AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCBuiltinType>(Method->GetResolvedReturnType())->GetPrimitive()) == (AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32));
		CHECK(AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCDeclRefExpr>(Member->GetBase())->GetDecl() == Run.Function(TEXT("F"))->GetParameters()[0]);
		CHECK(Run.Session->VerifyAST());
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesPostfix.ConstReceiverRejectsFieldMutationAndMutableMethod", "[Sema][BodiesPostfix]")
{
		for (const TCHAR* Expression : {TEXT("Obj.Value = 1"), TEXT("Obj.Mutate()")})
		{
			FSessionRun Run({{TEXT("ConstMember.as"), FString::Printf(TEXT("class Item { int Value; void Mutate(); } void F(const Item Obj) { %s; }"), Expression)}});
			CHECK(Run.ResolveDeclarations());
			CHECK_FALSE(Run.Session->AnalyzeBodies(1));
			CHECK(Run.BodyFragment(TEXT("F"))->HasErrors());
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesPostfix.ConstMethodCanBeCalledOnReadonlyReceiver", "[Sema][BodiesPostfix]")
{
		FSessionRun Run({{TEXT("ConstMethod.as"), TEXT("class Item { int Read() const; } int F(const Item Obj) { return Obj.Read(); }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		CHECK(Run.Session->VerifyAST());
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesPostfix.MutableReceiverPrefersNonConstOverloadOfEqualRank", "[Sema][BodiesPostfix]")
{
		FSessionRun Mutable({{TEXT("MutableRead.as"), TEXT(
			"class Item { int Read(); int Read() const; } int F(Item Obj) { return Obj.Read(); }")}});
		CHECK(Mutable.ResolveDeclarations());
		CHECK(Mutable.Session->AnalyzeBodies(1));
		auto* MutableCall = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCallExpr>(Returned(Mutable));
		auto* MutableMember = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCMemberExpr>(MutableCall->GetCallee());
		REQUIRE((MutableMember) != nullptr);
		auto* MutableMethod = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCFunctionDecl>(MutableMember->GetMember());
		CHECK_FALSE(MutableMethod->IsConstMethod());
		{
			INFO(TCHAR_TO_UTF8(*FString(Mutable.Session->GetVerificationError())));
			CHECK(Mutable.Session->VerifyAST());
		}
		FSessionRun ConstReceiver({{TEXT("ConstRead.as"), TEXT(
			"class Item { int Read(); int Read() const; } int F(const Item Obj) { return Obj.Read(); }")}});
		CHECK(ConstReceiver.ResolveDeclarations());
		CHECK(ConstReceiver.Session->AnalyzeBodies(1));
		auto* ConstCall = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCallExpr>(Returned(ConstReceiver));
		auto* ConstMember = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCMemberExpr>(ConstCall->GetCallee());
		REQUIRE((ConstMember) != nullptr);
		auto* ConstMethod = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCFunctionDecl>(ConstMember->GetMember());
		CHECK(ConstMethod->IsConstMethod());
		{
			INFO(TCHAR_TO_UTF8(*FString(ConstReceiver.Session->GetVerificationError())));
			CHECK(ConstReceiver.Session->VerifyAST());
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesPostfix.MutableReceiverPrefersNonConstIndexOverloadOfEqualRank", "[Sema][BodiesPostfix]")
{
		FSessionRun Mutable({{TEXT("MutableIndex.as"), TEXT(
			"class Item { int opIndex(int I); int opIndex(int I) const; } int F(Item Obj) { return Obj[0]; }")}});
		CHECK(Mutable.ResolveDeclarations());
		CHECK(Mutable.Session->AnalyzeBodies(1));
		auto* Index = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCArraySubscriptExpr>(Returned(Mutable));
		REQUIRE((Index) != nullptr);
		REQUIRE((Index->GetOperatorFunction()) != nullptr);
		CHECK_FALSE(Index->GetOperatorFunction()->IsConstMethod());
		{
			INFO(TCHAR_TO_UTF8(*FString(Mutable.Session->GetVerificationError())));
			CHECK(Mutable.Session->VerifyAST());
		}
		FSessionRun ConstReceiver({{TEXT("ConstIndex.as"), TEXT(
			"class Item { int opIndex(int I); int opIndex(int I) const; } int F(const Item Obj) { return Obj[0]; }")}});
		CHECK(ConstReceiver.ResolveDeclarations());
		CHECK(ConstReceiver.Session->AnalyzeBodies(1));
		auto* ConstIndex = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCArraySubscriptExpr>(Returned(ConstReceiver));
		REQUIRE((ConstIndex) != nullptr);
		CHECK(ConstIndex->GetOperatorFunction()->IsConstMethod());
		{
			INFO(TCHAR_TO_UTF8(*FString(ConstReceiver.Session->GetVerificationError())));
			CHECK(ConstReceiver.Session->VerifyAST());
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesPostfix.UnknownMemberRecoversLaterReturn", "[Sema][BodiesPostfix]")
{
		FSessionRun Run({{TEXT("MissingMember.as"), TEXT("class Item {} int F(Item Obj) { Obj.Missing; return 9; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK_FALSE(Run.Session->AnalyzeBodies(1));
		CHECK(Run.Session->SerializeStableBodyDiagnostics().Contains(TEXT("unresolved-member:Missing")));
		CHECK((AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(Returned(Run))->GetValue()) == (9ll));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesPostfix.IndexOperatorRetainsSelectedMethodAndReferenceCategory", "[Sema][BodiesPostfix]")
{
		FSessionRun Run({{TEXT("Index.as"), TEXT("class Buffer { int& opIndex(int Index); } int F(Buffer Values) { return Values[2]; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Index = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCArraySubscriptExpr>(Returned(Run));
		REQUIRE((Index) != nullptr);
		REQUIRE((Index->GetOperatorFunction()) != nullptr);
		CHECK((Index->GetOperatorFunction()->GetName()) == (FString(TEXT("opIndex"))));
		CHECK((Index->GetValueCategory()) == (AS_NAMESPACE_QUALIFIER asEValueCategory::LValue));
		CHECK(Index->GetExpressionQualType().IsReference());
		CHECK(Run.Session->VerifyAST());
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesPostfix.InvalidIndexReceiverAndArgumentAreDiagnosed", "[Sema][BodiesPostfix]")
{
		for (const TCHAR* Expression : {TEXT("3[0]"), TEXT("Values[true]")})
		{
			FSessionRun Run({{TEXT("IndexInvalid.as"), FString::Printf(TEXT("class Buffer { int opIndex(int Index); } void F(Buffer Values) { %s; }"), Expression)}});
			CHECK(Run.ResolveDeclarations());
			CHECK_FALSE(Run.Session->AnalyzeBodies(1));
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesPostfix.ExplicitCastRetainsAuthoredTargetAndOperand", "[Sema][BodiesPostfix]")
{
		FSessionRun Run({{TEXT("Cast.as"), TEXT("float64 F() { return Cast<float64>(1); }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Cast = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCExplicitCastExpr>(Returned(Run));
		REQUIRE((Cast) != nullptr);
		CHECK((Cast->GetTypeSyntax().GetQualifiedName()) == (FString(TEXT("float64"))));
		CHECK((AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(Cast->GetOperand())->GetValue()) == (1ll));
		CHECK((AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCBuiltinType>(Cast->GetExpressionType())->GetPrimitive()) == (AS_NAMESPACE_QUALIFIER asEPrimitiveType::Float64));
		CHECK(Run.Session->VerifyAST());
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesPostfix.PrimitiveConstructionIsNotAnUnresolvedFunctionCall", "[Sema][BodiesPostfix]")
{
		FSessionRun Run({{TEXT("PrimitiveConstruct.as"), TEXT("float32 F() { return float32(2); }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Construct = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCConstructExpr>(Returned(Run));
		REQUIRE((Construct) != nullptr);
		CHECK((Construct->GetConstructor()) == nullptr);
		REQUIRE((AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCImplicitCastExpr>(Construct->GetArguments()[0])) != nullptr);
		CHECK(Run.Session->VerifyAST());
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesPostfix.PrimitiveConversionRequiresOnePositionalArgumentAndRecovers", "[Sema][BodiesPostfix]")
{
		for (const TCHAR* Expression : {TEXT("int()"), TEXT("float64()"), TEXT("bool()"), TEXT("int(1, 2)"), TEXT("int(Value: 1)")})
		{
			FSessionRun Run({{TEXT("PrimitiveArguments.as"), FString::Printf(TEXT("int F() { %s; return 9; }"), Expression)}});
			CHECK(Run.ResolveDeclarations());
			{
				INFO(TCHAR_TO_UTF8(*FString(Expression)));
				CHECK_FALSE(Run.Session->AnalyzeBodies(1));
			}
			CHECK(Run.Session->SerializeStableBodyDiagnostics().Contains(TEXT("invalid-primitive-construction")));
			CHECK((AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(Returned(Run))->GetValue()) == (9ll));
			CHECK_FALSE(Run.Session->VerifyAST());
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesPostfix.RecordDefaultConstructionStillSelectsItsActualConstructor", "[Sema][BodiesPostfix]")
{
		FSessionRun Run({{TEXT("RecordDefaultConstruct.as"), TEXT("class Value { Value(); } Value F() { return Value(); }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Construct = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCConstructExpr>(Returned(Run));
		REQUIRE((Construct) != nullptr);
		REQUIRE((Construct->GetArguments().Num()) == (0));
		auto* Record = Run.Record(TEXT("Value"));
		CHECK(Construct->GetConstructor() == AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCFunctionDecl>(Record->Lookup(TEXT("Value"))[0]));
		const bool Verified = Run.Session->VerifyAST();
		{
			INFO(TCHAR_TO_UTF8(*FString(Run.Session->GetVerificationError())));
			CHECK(Verified);
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesPostfix.DirectLocalInitializationResolvesRealConstructor", "[Sema][BodiesPostfix]")
{
		FSessionRun Run({{TEXT("Construct.as"), TEXT("class Value { Value(int X); int Read(); } int F() { Value Local(7); return Local.Read(); }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Declaration = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCDeclStmt>(Body(Run)->GetStatements()[0]);
		auto* Construct = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCConstructExpr>(Declaration->GetInitializer());
		REQUIRE((Construct) != nullptr);
		REQUIRE((Construct->GetConstructor()) != nullptr);
		CHECK((Construct->GetConstructor()->GetFunctionKind()) == (AS_NAMESPACE_QUALIFIER asEFunctionKind::Constructor));
		CHECK((AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(Construct->GetArguments()[0])->GetValue()) == (7ll));
		CHECK(Run.Session->VerifyAST());
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesPostfix.NoMatchingConstructorDoesNotProduceSuccessfulBody", "[Sema][BodiesPostfix]")
{
		FSessionRun Run({{TEXT("ConstructInvalid.as"), TEXT("class Value { Value(int X); } void F() { Value Local(true); }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK_FALSE(Run.Session->AnalyzeBodies(1));
		CHECK(Run.Session->SerializeStableBodyDiagnostics().Contains(TEXT("unresolved-constructor")));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesPostfix.DefaultArgumentReferencesOneAuthoredInitializerTree", "[Sema][BodiesPostfix]")
{
		FSessionRun Run({{TEXT("Defaults.as"), TEXT("int Add(int Value = 6 * 7); int F() { return Add(); }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Parameter = Run.Function(TEXT("Add"))->GetParameters()[0];
		REQUIRE((AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCBinaryOperator>(Parameter->GetInitializer())) != nullptr);
		auto* Call = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCallExpr>(Returned(Run));
		auto* Default = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCDefaultArgumentExpr>(Call->GetArguments()[0]);
		REQUIRE((Default) != nullptr);
		CHECK(Default->GetParameter() == Parameter);
		CHECK((Call->GetArgumentSourceOrdinals()[0]) == (INDEX_NONE));
		CHECK(Run.Session->VerifyAST());
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesPostfix.NamedArgumentsReorderByParameterWithoutLosingAuthoredOrder", "[Sema][BodiesPostfix]")
{
		FSessionRun Run({{TEXT("Named.as"), TEXT("int Add(int A, int B); int F() { return Add(B: 4, A: 3); }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Call = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCallExpr>(Returned(Run));
		CHECK((AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(Call->GetArguments()[0])->GetValue()) == (3ll));
		CHECK((AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(Call->GetArguments()[1])->GetValue()) == (4ll));
		CHECK((Call->GetArgumentSourceOrdinals()[0]) == (1));
		CHECK((Call->GetArgumentSourceOrdinals()[1]) == (0));
		CHECK(Run.Session->VerifyAST());
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesPostfix.DuplicateUnknownAndMisorderedNamedArgumentsReject", "[Sema][BodiesPostfix]")
{
		for (const TCHAR* Arguments : {TEXT("A: 1, A: 2"), TEXT("Unknown: 1, B: 2"), TEXT("B: 1, 2")})
		{
			FSessionRun Run({{TEXT("NamedInvalid.as"), FString::Printf(TEXT("int Add(int A, int B); int F() { return Add(%s); }"), Arguments)}});
			CHECK(Run.ResolveDeclarations());
			CHECK_FALSE(Run.Session->AnalyzeBodies(1));
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesPostfix.DelegateVariableCallUsesCanonicalSignatureWithoutEngine", "[Sema][BodiesPostfix]")
{
		FSessionRun Run({{TEXT("DelegateCall.as"), TEXT("DECLARE_DELEGATE_RetVal_OneParam(int, Callback, int); int F(Callback Handler) { return Handler(2); }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Call = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCallExpr>(Returned(Run));
		auto* Callee = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCDeclRefExpr>(Call->GetCallee());
		CHECK(Callee->GetDecl() == Run.Function(TEXT("F"))->GetParameters()[0]);
		CHECK((AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCBuiltinType>(Call->GetExpressionType())->GetPrimitive()) == (AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32));
		CHECK(Run.Session->VerifyAST());
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesPostfix.NullReturnAcquiresActualHandleTypeThroughConversion", "[Sema][BodiesPostfix]")
{
		FSessionRun Run({{TEXT("Null.as"), TEXT("class Object {} Object@ F() { return nullptr; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Conversion = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCImplicitCastExpr>(Returned(Run));
		REQUIRE((Conversion) != nullptr);
		CHECK((Conversion->GetConversionKind()) == (AS_NAMESPACE_QUALIFIER asEImplicitConversionKind::NullToHandle));
		CHECK(Conversion->GetExpressionQualType().IsHandle());
		REQUIRE((AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCNullPtrLiteral>(Conversion->GetOperand())) != nullptr);
		CHECK(Run.Session->VerifyAST());
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesPostfix.NullCannotMasqueradeAsPrimitiveOrUntypedSuccess", "[Sema][BodiesPostfix]")
{
		for (const TCHAR* Source : {TEXT("int F() { return nullptr; }"), TEXT("void F() { nullptr; }")})
		{
			FSessionRun Run({{TEXT("NullInvalid.as"), Source}});
			CHECK(Run.ResolveDeclarations());
			CHECK_FALSE(Run.Session->AnalyzeBodies(1));
			CHECK_FALSE(Run.Session->VerifyAST());
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesPostfix.CharacterLiteralDecodingPreservesNullAndSupplementaryCodePoints", "[Sema][BodiesPostfix]")
{
		AS_NAMESPACE_QUALIFIER asSTypeContextOptions Options; Options.UseCharacterLiterals = true;
		auto Context = MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>(Options);
		const TPair<const TCHAR*, uint64> Cases[] = {
			{TEXT("'\\0'"), 0}, {TEXT("'\\u5C3E'"), 0x5C3E},
			{TEXT("'\\U0001F642'"), 0x1F642}, {TEXT("'\\\\'"), 0x5C}
		};
		for (const auto& Case : Cases)
		{
			FSessionRun Run({{TEXT("Character.as"), FString::Printf(TEXT("uint F() { return %s; }"), Case.Key)}}, {}, Context);
			CHECK(Run.ResolveDeclarations());
			CHECK(Run.Session->AnalyzeBodies(1));
			const auto* Literal = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(Returned(Run));
			REQUIRE((Literal) != nullptr);
			if (Literal) CHECK((Literal->GetUnsignedValue()) == (Case.Value));
			CHECK(Run.Session->VerifyAST());
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesPostfix.StringEscapesUseDeclaredProviderAndDecodedValue", "[Sema][BodiesPostfix]")
{
		FSessionRun Run({{TEXT("String.as"), TEXT("class FString {} FString F() { return \"line\\n\\u0041\"; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Literal = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCStringLiteral>(Returned(Run));
		REQUIRE((Literal) != nullptr);
		CHECK((Literal->GetValue()) == (FString(TEXT("line\nA"))));
		CHECK((Literal->GetExpressionType()->GetKind()) == (AS_NAMESPACE_QUALIFIER asETypeKind::Nominal));
		CHECK(Run.Session->VerifyAST());
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesPostfix.MalformedEscapeAndMissingStringProviderAreErrors", "[Sema][BodiesPostfix]")
{
		for (const TCHAR* Source : {TEXT("class FString {} FString F() { return \"\\q\"; }"), TEXT("void F() { \"text\"; }")})
		{
			FSessionRun Run({{TEXT("StringInvalid.as"), Source}});
			CHECK(Run.ResolveDeclarations());
			CHECK_FALSE(Run.Session->AnalyzeBodies(1));
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesFinalization.NestedExitsCarryTypedTargetsAndReverseCleanup", "[Sema][BodiesFinalization]")
{
		FSessionRun Run({{TEXT("Lifetime.as"), TEXT("class Owned {}; int F() { Owned A; Owned B; while(true) { Owned C; break; } return 0; }\n")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(4));
		const AS_NAMESPACE_QUALIFIER asCBodyFragment* Fragment = Run.BodyFragment(TEXT("F"));
		CHECK(Fragment != nullptr);
		const TConstArrayView<AS_NAMESPACE_QUALIFIER asSBodyExitCleanup> Exits = Fragment->GetLifetimePlan().GetExitCleanups();
		REQUIRE((Exits.Num()) == (2));
		CHECK((Exits[0].Exit->GetKind()) == (AS_NAMESPACE_QUALIFIER asEStmtKind::Break));
		REQUIRE((Exits[0].Obligations.Num()) == (1));
		CHECK(Exits[0].Obligations[0].StableLocalKey.Contains(TEXT(":C")));
		CHECK((Exits[1].Exit->GetKind()) == (AS_NAMESPACE_QUALIFIER asEStmtKind::Return));
		REQUIRE((Exits[1].Obligations.Num()) == (2));
		CHECK(Exits[1].Obligations[0].StableLocalKey.Contains(TEXT(":B")));
		CHECK(Exits[1].Obligations[1].StableLocalKey.Contains(TEXT(":A")));
		auto* Body = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Run.Function(TEXT("F"))->GetBody());
		auto* While = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCWhileStmt>(Body->GetStatements()[2]);
		auto* WhileBody = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(While->GetBody());
		CHECK(AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCBreakStmt>(WhileBody->GetStatements()[1])->GetTarget() == While);
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesFinalization.InvalidConstructionDoesNotInventCleanup", "[Sema][BodiesFinalization]")
{
		FSessionRun Run({{TEXT("Invalid.as"), TEXT("int F() { Missing A; return 0; }\n")}});
		CHECK(Run.ResolveDeclarations());
		CHECK_FALSE(Run.Session->AnalyzeBodies(1));
		const AS_NAMESPACE_QUALIFIER asCBodyFragment* Fragment = Run.BodyFragment(TEXT("F"));
		CHECK(Fragment != nullptr);
		CHECK(Fragment->HasErrors());
		REQUIRE((Fragment->GetLifetimePlan().GetConstructedLocals().Num()) == (0));
		CHECK(Run.Session->SerializeStableBodyDiagnostics().Contains(TEXT("unresolved-local-type:Missing")));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesFinalization.RecoveryExpressionKeepsTheLaterStatement", "[Sema][BodiesFinalization]")
{
		FSessionRun Run({{TEXT("Recover.as"), TEXT("int F() { return Missing(; return 2; }\n")}});
		CHECK(Run.ResolveDeclarations());
		CHECK_FALSE(Run.Session->AnalyzeBodies(1));
		auto* Body = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Run.Function(TEXT("F"))->GetBody());
		REQUIRE((Body->GetStatements().Num()) == (2));
		auto* First = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCReturnStmt>(Body->GetStatements()[0]);
		auto* Recovery = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCRecoveryExpr>(First->GetValue());
		CHECK(Recovery != nullptr);
		CHECK((Recovery->GetExpressionType()->GetKind()) == (AS_NAMESPACE_QUALIFIER asETypeKind::Error));
		auto* Second = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCReturnStmt>(Body->GetStatements()[1]);
		CHECK((AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(Second->GetValue())->GetValue()) == (2ll));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesFinalization.MalformedBodyDoesNotEraseALaterFunction", "[Sema][BodiesFinalization]")
{
		FSessionRun Run({{TEXT("Functions.as"), TEXT("int Bad() { ???; } int Good() { return 9; }\n")}});
		CHECK(Run.ResolveDeclarations());
		CHECK_FALSE(Run.Session->AnalyzeBodies(4));
		CHECK(Run.BodyFragment(TEXT("Bad"))->HasErrors());
		CHECK_FALSE(Run.BodyFragment(TEXT("Good"))->HasErrors());
		auto* GoodBody = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Run.Function(TEXT("Good"))->GetBody());
		auto* Return = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCReturnStmt>(GoodBody->GetStatements()[0]);
		CHECK((AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(Return->GetValue())->GetValue()) == (9ll));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesFinalization.ReversedInputsProduceEqualBodyResults", "[Sema][BodiesFinalization]")
{
		const TPair<FString, FString> A(TEXT("A.as"), TEXT("int Caller() { return Callee(); }\n"));
		const TPair<FString, FString> B(TEXT("B.as"), TEXT("int Callee() { return 3; }\n"));
		FSessionRun First({A, B});
		FSessionRun Second({B, A});
		First.ResolveDeclarations(); Second.ResolveDeclarations();
		First.Session->AnalyzeBodies(1); Second.Session->AnalyzeBodies(1);
		CHECK((Second.Session->SerializeStableBodyProjection()) == (First.Session->SerializeStableBodyProjection()));
		CHECK((Second.Session->SerializeStableBodyDiagnostics()) == (First.Session->SerializeStableBodyDiagnostics()));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesFinalization.WorkerCountDoesNotChangeBodyResults", "[Sema][BodiesFinalization]")
{
		const TArray<TPair<FString, FString>> Sources = {
			{TEXT("A.as"), TEXT("int A() { return B(); }\n")},
			{TEXT("B.as"), TEXT("int B() { return 4; }\n")}};
		FSessionRun One(Sources);
		FSessionRun Four(Sources);
		One.ResolveDeclarations(); Four.ResolveDeclarations();
		One.Session->AnalyzeBodies(1); Four.Session->AnalyzeBodies(4);
		CHECK((Four.Session->SerializeStableBodyProjection()) == (One.Session->SerializeStableBodyProjection()));
		CHECK((Four.Session->SerializeStableBodyDiagnostics()) == (One.Session->SerializeStableBodyDiagnostics()));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesFinalization.DeclarationErrorsSkipInvalidBodiesButAnalyzeValidOnes", "[Sema][BodiesFinalization]")
{
		FSessionRun Run({{TEXT("Mixed.as"), TEXT("Missing Bad() { return 1; } int Good() { return 5; }\n")}});
		Run.Session->CloseDeclarationBarrier();
		CHECK_FALSE(Run.Session->ResolveDeclarations(1));
		CHECK_FALSE(Run.Session->AnalyzeBodies(1));
		CHECK(Run.Function(TEXT("Bad")) == nullptr);
		CHECK(Run.Function(TEXT("Good"))->GetBody() != nullptr);
		CHECK_FALSE(Run.Session->AreBodiesAnalyzed());
	}

}
