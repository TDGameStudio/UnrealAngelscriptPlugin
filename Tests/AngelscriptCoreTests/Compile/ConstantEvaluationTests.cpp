#include "TestHarness.h"
#include "frontend/AST/as_ast_context.h"
#include "frontend/Basic/as_source_manager.h"
#include "frontend/Sema/as_constant_evaluator.h"

namespace AngelscriptIntegralConstantTests
{

namespace
{
		struct FGraph
		{
			asCSourceManager Sources;
			asCASTContext Context{Sources};
			asCIntegerLiteral* Integer(int64 Value, asEPrimitiveType Kind = asEPrimitiveType::Int32)
			{
				auto* Node = Context.Create<asCIntegerLiteral>(Value, asCSourceRange{});
				Node->SetExpressionSemantics(Context.GetBuiltinType(Kind), asEValueCategory::PRValue); return Node;
			}
			asCBinaryOperator* Binary(asEBinaryOperator Op, asCExpr* Left, asCExpr* Right, asEPrimitiveType Kind = asEPrimitiveType::Int32)
			{
				auto* Node = Context.Create<asCBinaryOperator>(Op, Left, Right, asCSourceRange{}, asCSourceRange{});
				Node->SetExpressionSemantics(Context.GetBuiltinType(Kind), asEValueCategory::PRValue); return Node;
			}
		};
}

TEST_CASE("AngelscriptCore.Compile.IntegralConstants.TypedArithmeticAndBitwiseValuesAreEvaluatedWithoutAnEngine", "[Compile][IntegralConstants]")
{
		FGraph G;
		auto* Product = G.Binary(asEBinaryOperator::Multiply, G.Integer(6), G.Integer(7));
		auto* Shift = G.Binary(asEBinaryOperator::ShiftLeft, G.Integer(1), G.Integer(4));
		auto Value = asEvaluateIntegralConstant(*G.Binary(asEBinaryOperator::BitwiseOr, Product, Shift));
		CHECK(Value.Status == asEConstantEvaluationStatus::Succeeded);
		CHECK((Value.Bits) == (uint64(58))); CHECK((Value.BitWidth) == (uint8(32)));
		CHECK(Value.bSigned);
	}

TEST_CASE("AngelscriptCore.Compile.IntegralConstants.ShortCircuitDoesNotEvaluateAnUnreachableDivision", "[Compile][IntegralConstants]")
{
		FGraph G;
		auto* Division = G.Binary(asEBinaryOperator::Divide, G.Integer(1), G.Integer(0));
		auto Value = asEvaluateIntegralConstant(*G.Binary(asEBinaryOperator::LogicalAnd, G.Integer(0), Division, asEPrimitiveType::Bool));
		CHECK(Value.Status == asEConstantEvaluationStatus::Succeeded);
		CHECK((Value.Bits) == (uint64(0)));
		CHECK(asEvaluateIntegralConstant(*Division).Status == asEConstantEvaluationStatus::DivideByZero);
	}

TEST_CASE("AngelscriptCore.Compile.IntegralConstants.SignedOverflowAndInvalidShiftFailAtTheActualOperator", "[Compile][IntegralConstants]")
{
		FGraph G;
		auto* Overflow = G.Binary(asEBinaryOperator::Add, G.Integer(MAX_int32), G.Integer(1));
		const auto Value = asEvaluateIntegralConstant(*Overflow);
		CHECK(Value.Status == asEConstantEvaluationStatus::Overflow); CHECK(Value.FailureNode == Overflow);
		CHECK(asEvaluateIntegralConstant(*G.Binary(asEBinaryOperator::ShiftLeft, G.Integer(1), G.Integer(32))).Status == asEConstantEvaluationStatus::InvalidShift);
	}

TEST_CASE("AngelscriptCore.Compile.IntegralConstants.UnsignedArithmeticWrapsAtItsDeclaredWidth", "[Compile][IntegralConstants]")
{
		FGraph G;
		const auto Value = asEvaluateIntegralConstant(*G.Binary(asEBinaryOperator::Add, G.Integer(MAX_uint32, asEPrimitiveType::UInt32), G.Integer(1, asEPrimitiveType::UInt32), asEPrimitiveType::UInt32));
		CHECK(Value.Status == asEConstantEvaluationStatus::Succeeded); CHECK((Value.Bits) == (uint64(0)));
	}

TEST_CASE("AngelscriptCore.Compile.IntegralConstants.CheckedCaseConversionPreservesOutputOnFailure", "[Compile][IntegralConstants]")
{
		FGraph G; asCQualType Byte;
		asCQualType::TryCreate(G.Context.GetBuiltinType(asEPrimitiveType::UInt8), asETypeQualifiers::None, Byte);
		uint64 Bits = 99;
		CHECK_FALSE(asTryConvertIntegralConstant(asEvaluateIntegralConstant(*G.Integer(256)), Byte, Bits));
		CHECK((Bits) == (uint64(99)));
		CHECK(asTryConvertIntegralConstant(asEvaluateIntegralConstant(*G.Integer(255)), Byte, Bits));
		CHECK((Bits) == (uint64(255)));
	}

TEST_CASE("AngelscriptCore.Compile.IntegralConstants.UnresolvedEnumReferenceBecomesConcreteAfterResolution", "[Compile][IntegralConstants]")
{
		FGraph G;
		auto* Constant = G.Context.Create<asCEnumConstantDecl>(TEXT("Forward"), 0, true, asCSourceRange{}); Constant->MarkValueUnresolved();
		auto* Ref = G.Context.Create<asCDeclRefExpr>(Constant, asCSourceRange{}); Ref->SetExpressionSemantics(G.Context.GetBuiltinType(asEPrimitiveType::Int32), asEValueCategory::PRValue);
		CHECK(asEvaluateIntegralConstant(*Ref).Status == asEConstantEvaluationStatus::UnresolvedReference);
		Constant->SetResolvedValue(42);
		CHECK((asEvaluateIntegralConstant(*Ref).Bits) == (uint64(42)));
	}

TEST_CASE("AngelscriptCore.Compile.IntegralConstants.LogicalAndArithmeticRightShiftKeepMaintainedASMeanings", "[Compile][IntegralConstants]")
{
		FGraph G;
		const auto Logical = asEvaluateIntegralConstant(*G.Binary(asEBinaryOperator::ShiftRight, G.Integer(-2), G.Integer(1)));
		const auto Arithmetic = asEvaluateIntegralConstant(*G.Binary(asEBinaryOperator::ShiftRightArithmetic, G.Integer(-2), G.Integer(1)));
		const auto UnsignedArithmetic = asEvaluateIntegralConstant(*G.Binary(
			asEBinaryOperator::ShiftRightArithmetic,
			G.Integer(static_cast<int64>(0x80000000u), asEPrimitiveType::UInt32),
			G.Integer(1), asEPrimitiveType::UInt32));
		CHECK((Logical.Bits) == (uint64(0x7fffffff)));
		CHECK((Arithmetic.Bits) == (uint64(0xffffffff)));
		// AngelScript's >>> selects an arithmetic DWORD operation even when
		// the stored bit pattern has an unsigned declared type.
		CHECK((UnsignedArithmetic.Bits) == (uint64(0xc0000000)));
	}

TEST_CASE("AngelscriptCore.Compile.IntegralConstants.CrossWidthDenominatorIsNormalizedBeforeCheckedDivision", "[Compile][IntegralConstants]")
{
		FGraph G;
		// This deliberately inconsistent typed graph is not publishable, but
		// the pure query must still reject it without reaching native 1 / 0.
		const auto Value = asEvaluateIntegralConstant(*G.Binary(
			asEBinaryOperator::Divide,
			G.Integer(1, asEPrimitiveType::Int8),
			G.Integer(256, asEPrimitiveType::Int16),
			asEPrimitiveType::Int8));
		CHECK(Value.Status == asEConstantEvaluationStatus::DivideByZero);
	}

TEST_CASE("AngelscriptCore.Compile.IntegralConstants.Int64MinimumDivisionAndNegationRejectOverflowWithoutNativeUB", "[Compile][IntegralConstants]")
{
		FGraph G;
		auto* Minimum = G.Integer(MIN_int64, asEPrimitiveType::Int64);
		const auto Division = asEvaluateIntegralConstant(*G.Binary(
			asEBinaryOperator::Divide, Minimum,
			G.Integer(-1, asEPrimitiveType::Int64), asEPrimitiveType::Int64));
		auto* Negation = G.Context.Create<asCUnaryOperator>(
			asEUnaryOperator::Minus, G.Integer(MIN_int64, asEPrimitiveType::Int64),
			asCSourceRange{}, asCSourceRange{});
		Negation->SetExpressionSemantics(
			G.Context.GetBuiltinType(asEPrimitiveType::Int64), asEValueCategory::PRValue);
		const auto Negated = asEvaluateIntegralConstant(*Negation);
		CHECK(Division.Status == asEConstantEvaluationStatus::Overflow);
		CHECK(Negated.Status == asEConstantEvaluationStatus::Overflow);
	}

TEST_CASE("AngelscriptCore.Compile.IntegralConstants.SignedLeftShiftUsesTheMaintainedFixedWidthBitPattern", "[Compile][IntegralConstants]")
{
		FGraph G;
		const auto HighBit = asEvaluateIntegralConstant(*G.Binary(asEBinaryOperator::ShiftLeft, G.Integer(1), G.Integer(31)));
		const auto Negative = asEvaluateIntegralConstant(*G.Binary(asEBinaryOperator::ShiftLeft, G.Integer(-2), G.Integer(1)));
		CHECK((HighBit.Status == asEConstantEvaluationStatus::Succeeded && Negative.Status == asEConstantEvaluationStatus::Succeeded));
		CHECK((HighBit.Bits) == (uint64(0x80000000))); CHECK((Negative.Bits) == (uint64(0xfffffffc)));
	}

TEST_CASE("AngelscriptCore.Compile.IntegralConstants.FloatingConstantArithmeticCanFeedAnExplicitIntegralCast", "[Compile][IntegralConstants]")
{
		FGraph G;
		auto* A = G.Context.Create<asCFloatingLiteral>(21.25, asCSourceRange{});
		auto* B = G.Context.Create<asCFloatingLiteral>(2.0, asCSourceRange{});
		A->SetExpressionSemantics(G.Context.GetBuiltinType(asEPrimitiveType::Float64), asEValueCategory::PRValue);
		B->SetExpressionSemantics(G.Context.GetBuiltinType(asEPrimitiveType::Float64), asEValueCategory::PRValue);
		auto* Product = G.Binary(asEBinaryOperator::Multiply, A, B, asEPrimitiveType::Float64);
		auto* Cast = G.Context.Create<asCExplicitCastExpr>(Product, asSTypeSyntax{}, asCSourceRange{});
		Cast->SetExpressionSemantics(G.Context.GetBuiltinType(asEPrimitiveType::Int32), asEValueCategory::PRValue);
		const auto Value = asEvaluateIntegralConstant(*Cast);
		CHECK(Value.Status == asEConstantEvaluationStatus::Succeeded); CHECK((Value.Bits) == (uint64(42)));
	}

TEST_CASE("AngelscriptCore.Compile.IntegralConstants.ConstFloatingReferenceArithmeticCanFeedBuiltinIntegralConstruction", "[Compile][IntegralConstants]")
{
		FGraph G;
		auto* ScaleValue = G.Context.Create<asCFloatingLiteral>(2.0, asCSourceRange{});
		ScaleValue->SetExpressionSemantics(
			G.Context.GetBuiltinType(asEPrimitiveType::Float64), asEValueCategory::PRValue);
		auto* Scale = G.Context.Create<asCVarDecl>(asEDeclKind::Var, TEXT("Scale"), asCSourceRange{});
		asCQualType ConstFloat;
		CHECK(asCQualType::TryCreate(
			G.Context.GetBuiltinType(asEPrimitiveType::Float64), asETypeQualifiers::Const, ConstFloat));
		CHECK(Scale->SetResolvedQualType(ConstFloat));
		CHECK(Scale->SetInitializer(ScaleValue));
		auto* ScaleReference = G.Context.Create<asCDeclRefExpr>(Scale, asCSourceRange{});
		ScaleReference->SetExpressionQualType(ConstFloat, asEValueCategory::LValue);
		auto* Value = G.Context.Create<asCFloatingLiteral>(21.25, asCSourceRange{});
		Value->SetExpressionSemantics(
			G.Context.GetBuiltinType(asEPrimitiveType::Float64), asEValueCategory::PRValue);
		auto* Product = G.Binary(
			asEBinaryOperator::Multiply, Value, ScaleReference, asEPrimitiveType::Float64);
		asSTypeSyntax IntSyntax;
		IntSyntax.NameParts.Add(TEXT("int"));
		auto* Construct = G.Context.Create<asCConstructExpr>(
			MoveTemp(IntSyntax), TArray<asCExpr*>{Product}, nullptr, asCSourceRange{});
		Construct->SetExpressionSemantics(
			G.Context.GetBuiltinType(asEPrimitiveType::Int32), asEValueCategory::PRValue);
		const auto Result = asEvaluateIntegralConstant(*Construct);
		CHECK(Result.Status == asEConstantEvaluationStatus::Succeeded);
		CHECK((Result.Bits) == (uint64(42)));
	}

TEST_CASE("AngelscriptCore.Compile.IntegralConstants.NestedBuiltinFloatingConstructionFeedsCheckedIntegralConstruction", "[Compile][IntegralConstants]")
{
		FGraph G;
		auto* Scale = G.Context.Create<asCFloatingLiteral>(2.0, asCSourceRange{});
		Scale->SetExpressionSemantics(
			G.Context.GetBuiltinType(asEPrimitiveType::Float64), asEValueCategory::PRValue);
		asSTypeSyntax FloatSyntax;
		FloatSyntax.NameParts.Add(TEXT("float64"));
		auto* FloatingConstruct = G.Context.Create<asCConstructExpr>(
			MoveTemp(FloatSyntax), TArray<asCExpr*>{G.Integer(21)}, nullptr, asCSourceRange{});
		FloatingConstruct->SetExpressionSemantics(
			G.Context.GetBuiltinType(asEPrimitiveType::Float64), asEValueCategory::PRValue);
		auto* Product = G.Binary(
			asEBinaryOperator::Multiply, FloatingConstruct, Scale, asEPrimitiveType::Float64);
		asSTypeSyntax IntSyntax;
		IntSyntax.NameParts.Add(TEXT("int"));
		auto* IntegralConstruct = G.Context.Create<asCConstructExpr>(
			MoveTemp(IntSyntax), TArray<asCExpr*>{Product}, nullptr, asCSourceRange{});
		IntegralConstruct->SetExpressionSemantics(
			G.Context.GetBuiltinType(asEPrimitiveType::Int32), asEValueCategory::PRValue);
		const auto Result = asEvaluateIntegralConstant(*IntegralConstruct);
		CHECK(Result.Status == asEConstantEvaluationStatus::Succeeded);
		CHECK((Result.Bits) == (uint64(42)));

		asSTypeSyntax EmptySyntax;
		auto* WrongArity = G.Context.Create<asCConstructExpr>(
			EmptySyntax, TArray<asCExpr*>{}, nullptr, asCSourceRange{});
		WrongArity->SetExpressionSemantics(
			G.Context.GetBuiltinType(asEPrimitiveType::Int32), asEValueCategory::PRValue);
		auto* UserConstructor = G.Context.Create<asCFunctionDecl>(TEXT("int"), asCSourceRange{});
		auto* UserCall = G.Context.Create<asCConstructExpr>(
			MoveTemp(EmptySyntax), TArray<asCExpr*>{G.Integer(1)}, UserConstructor, asCSourceRange{});
		UserCall->SetExpressionSemantics(
			G.Context.GetBuiltinType(asEPrimitiveType::Int32), asEValueCategory::PRValue);
		CHECK(asEvaluateIntegralConstant(*WrongArity).Status == asEConstantEvaluationStatus::NotConstant);
		CHECK(asEvaluateIntegralConstant(*UserCall).Status == asEConstantEvaluationStatus::NotConstant);
	}

TEST_CASE("AngelscriptCore.Compile.IntegralConstants.FloatingConversionChecksRangeBeforeNativeConversion", "[Compile][IntegralConstants]")
{
		FGraph G;
		auto* Literal = G.Context.Create<asCFloatingLiteral>(2147483648.0, asCSourceRange{});
		Literal->SetExpressionSemantics(G.Context.GetBuiltinType(asEPrimitiveType::Float64), asEValueCategory::PRValue);
		auto* Cast = G.Context.Create<asCExplicitCastExpr>(Literal, asSTypeSyntax{}, asCSourceRange{});
		Cast->SetExpressionSemantics(G.Context.GetBuiltinType(asEPrimitiveType::Int32), asEValueCategory::PRValue);
		const auto Value = asEvaluateIntegralConstant(*Cast);
		CHECK((Value.Status == asEConstantEvaluationStatus::Overflow && Value.FailureNode == Cast));
	}

}
