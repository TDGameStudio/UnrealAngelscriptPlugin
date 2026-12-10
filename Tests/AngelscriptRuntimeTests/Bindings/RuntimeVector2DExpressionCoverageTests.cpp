#include "BindTestHarness.h"
#include "RuntimeBoundValueTestInvokers.h"

#if WITH_ANGELSCRIPT_TESTS

using namespace AngelscriptBoundValueTest;

struct FBindFixture_RuntimeVector2DExpressionCoverageTests_Vector2DExpressionCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	static asIScriptModule* CompileVector2DExpression(FRuntimeLiteralFixture& Runtime, const TCHAR* Name, const FString& Source)
	{
		FCompileObservation Observation;
		return Runtime.Compile(FName(Name), FString(Name) + TEXT(".as"), Source, Observation)
			? Runtime.CompiledOwner->GetScriptEngine()->GetModule(TCHAR_TO_UTF8(Name)) : nullptr;
	}

	template<typename T>
	void ExpectGlobalReturn(asIScriptModule* Module, const TCHAR* Declaration, const T& Expected, const TCHAR* Message)
	{
		ASSERT_THAT(IsNotNull(Module, TEXT("Original vector expression module must compile")));
		if (!Module) return;
		FBoundValueVmInvoker Invoker(*TestRunner, *Module, Declaration);
		if constexpr (std::is_floating_point_v<T>)
		{
			const double Actual = Invoker.CallAndReturn<double>(0.0);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(static_cast<double>(Expected), Actual, 0.0001), Message));
		}
		else if constexpr (std::is_same_v<T, bool> || std::is_same_v<T, int32>)
		{
			ASSERT_THAT(AreEqual(Expected, Invoker.CallAndReturn(T{}), Message));
		}
		else
		{
			T Result = FVector2D::ZeroVector;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			ASSERT_THAT(AreEqual(Expected, Result, Message));
		}
	}


	bool ExpectVector2DRejection(const TCHAR* Name, const FString& Source, std::initializer_list<const TCHAR*> Reasons)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		FCompileObservation Observation;
		const bool bCompiled = Runtime.Compile(FName(Name), FString(Name) + TEXT(".as"), Source, Observation);
		TestRunner->AddInfo(FString::Printf(TEXT("OriginalVector2DExpressionBoundary %s Compiled=%d"), Name, bCompiled));
		if (bCompiled || Observation.CompiledModuleCount != 0) return false;
		bool bMatched = true;
		for (const TCHAR* Reason : Reasons)
		{
			bMatched &= TestRunner->TestTrue(Reason, Observation.Diagnostics.ContainsByPredicate([&](const FCompileDiagnosticObservation& Diagnostic)
			{
				return Diagnostic.bIsError && Diagnostic.Message.Contains(Reason, ESearchCase::CaseSensitive);
			}));
		}
		return bMatched;
	}

	void Vector2DConstruction()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		FVector2D ConstructDefault()
		{
			return FVector2D();
		}

		FVector2D ConstructTwoParams()
		{
			return FVector2D(3.5, 7.2);
		}

		FVector2D ConstructZeroVector()
		{
			return FVector2D::ZeroVector;
		}

		FVector2D ConstructUnitVector()
		{
			return FVector2D::UnitVector;
		}
		)AS");
		asIScriptModule* Module = CompileVector2DExpression(Runtime, TEXT("ASCovFVector2DExpr_Construct"), Source);

		{
			const FString RejectedSource = TEXT(R"AS(
				void TryUnsupportedVector2DConstruction()
				{
					FVector2D Single = FVector2D(5.0);
					FVector2D One = FVector2D::One;
					FVector2D UnitX = FVector2D::UnitX;
					FVector2D UnitY = FVector2D::UnitY;
				}
				)AS");
			ASSERT_THAT(IsTrue(ExpectVector2DRejection(TEXT("ASCovFVector2DExpr_ConstructUnsupported"), RejectedSource,
				{ TEXT("ASCovFVector2DExpr_ConstructUnsupported:3:25: no-matching-constructor"), TEXT("ASCovFVector2DExpr_ConstructUnsupported:4:22: unresolved reference 'FVector2D::One'"), TEXT("ASCovFVector2DExpr_ConstructUnsupported:5:24: unresolved reference 'FVector2D::UnitX'"), TEXT("ASCovFVector2DExpr_ConstructUnsupported:6:24: unresolved reference 'FVector2D::UnitY'") }), TEXT("FVector2D single-value constructor and unbound constants should remain explicit unsupported boundaries")));
		}

		ExpectGlobalReturn<FVector2D>(Module, TEXT("FVector2D ConstructDefault()"), FVector2D::ZeroVector, TEXT("FVector2D() default"));
		ExpectGlobalReturn<FVector2D>(Module, TEXT("FVector2D ConstructTwoParams()"), FVector2D(3.5, 7.2), TEXT("FVector2D(X,Y)"));
		ExpectGlobalReturn<FVector2D>(Module, TEXT("FVector2D ConstructZeroVector()"), FVector2D::ZeroVector, TEXT("FVector2D::ZeroVector"));
		ExpectGlobalReturn<FVector2D>(Module, TEXT("FVector2D ConstructUnitVector()"), FVector2D::UnitVector, TEXT("FVector2D::UnitVector"));


	}

	// -------------------------------------------------------------------------
	// FVector2D arithmetic operators: +, -, *, /, unary -, compound assignment.
	// -------------------------------------------------------------------------
	void Vector2DArithmeticOperators()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		FVector2D OpAdd()
		{
			FVector2D a = FVector2D(1.5, 2.5);
			FVector2D b = FVector2D(3.0, 4.0);
			return a + b;
		}

		FVector2D OpSubtract()
		{
			FVector2D a = FVector2D(10.0, 20.0);
			FVector2D b = FVector2D(3.0, 5.0);
			return a - b;
		}

		FVector2D OpMultiplyScalar()
		{
			FVector2D v = FVector2D(2.0, 3.0);
			return v * 4.0;
		}

		FVector2D OpDivideScalar()
		{
			FVector2D v = FVector2D(20.0, 40.0);
			return v / 2.0;
		}

		FVector2D OpNegate()
		{
			FVector2D v = FVector2D(5.0, 10.0);
			return -v;
		}

		FVector2D OpCompoundAdd()
		{
			FVector2D v = FVector2D(1.0, 2.0);
			v += FVector2D(3.0, 4.0);
			return v;
		}

		FVector2D OpCompoundSubtract()
		{
			FVector2D v = FVector2D(10.0, 15.0);
			v -= FVector2D(2.0, 5.0);
			return v;
		}

		FVector2D OpCompoundMultiply()
		{
			FVector2D v = FVector2D(3.0, 6.0);
			v *= 2.0;
			return v;
		}

		FVector2D OpCompoundDivide()
		{
			FVector2D v = FVector2D(20.0, 40.0);
			v /= 4.0;
			return v;
		}
		)AS");
		asIScriptModule* Module = CompileVector2DExpression(Runtime, TEXT("ASCovFVector2DExpr_Arithmetic"), Source);

		ExpectGlobalReturn<FVector2D>(Module, TEXT("FVector2D OpAdd()"), FVector2D(4.5, 6.5), TEXT("vector2d addition"));
		ExpectGlobalReturn<FVector2D>(Module, TEXT("FVector2D OpSubtract()"), FVector2D(7.0, 15.0), TEXT("vector2d subtraction"));
		ExpectGlobalReturn<FVector2D>(Module, TEXT("FVector2D OpMultiplyScalar()"), FVector2D(8.0, 12.0), TEXT("vector2d * scalar"));
		ExpectGlobalReturn<FVector2D>(Module, TEXT("FVector2D OpDivideScalar()"), FVector2D(10.0, 20.0), TEXT("vector2d / scalar"));
		ExpectGlobalReturn<FVector2D>(Module, TEXT("FVector2D OpNegate()"), FVector2D(-5.0, -10.0), TEXT("vector2d negation"));
		ExpectGlobalReturn<FVector2D>(Module, TEXT("FVector2D OpCompoundAdd()"), FVector2D(4.0, 6.0), TEXT("vector2d += "));
		ExpectGlobalReturn<FVector2D>(Module, TEXT("FVector2D OpCompoundSubtract()"), FVector2D(8.0, 10.0), TEXT("vector2d -= "));
		ExpectGlobalReturn<FVector2D>(Module, TEXT("FVector2D OpCompoundMultiply()"), FVector2D(6.0, 12.0), TEXT("vector2d *= "));
		ExpectGlobalReturn<FVector2D>(Module, TEXT("FVector2D OpCompoundDivide()"), FVector2D(5.0, 10.0), TEXT("vector2d /= "));
	}

	// -------------------------------------------------------------------------
	// FVector2D comparison operators: ==, !=.
	// -------------------------------------------------------------------------
	void Vector2DComparisonOperators()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		bool OpEquals_True()
		{
			FVector2D a = FVector2D(1.5, 2.5);
			FVector2D b = FVector2D(1.5, 2.5);
			return a == b;
		}

		bool OpEquals_False()
		{
			FVector2D a = FVector2D(1.5, 2.5);
			FVector2D b = FVector2D(3.0, 4.0);
			return a == b;
		}

		bool OpNotEquals_True()
		{
			FVector2D a = FVector2D(1.0, 2.0);
			FVector2D b = FVector2D(3.0, 4.0);
			return a != b;
		}

		bool OpNotEquals_False()
		{
			FVector2D a = FVector2D(5.5, 6.5);
			FVector2D b = FVector2D(5.5, 6.5);
			return a != b;
		}
		)AS");
		asIScriptModule* Module = CompileVector2DExpression(Runtime, TEXT("ASCovFVector2DExpr_Comparison"), Source);

		ExpectGlobalReturn<bool>(Module, TEXT("bool OpEquals_True()"), true, TEXT("vector2d == (equal)"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool OpEquals_False()"), false, TEXT("vector2d == (not equal)"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool OpNotEquals_True()"), true, TEXT("vector2d != (not equal)"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool OpNotEquals_False()"), false, TEXT("vector2d != (equal)"));
	}

	// -------------------------------------------------------------------------
	// FVector2D dot product via bound method. The `|` operator is not exposed
	// for FVector2D on the current AS binding surface.
	// -------------------------------------------------------------------------
	void Vector2DDotProduct()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		float DotProductOrthogonal()
		{
			FVector2D a = FVector2D(1.0, 0.0);
			FVector2D b = FVector2D(0.0, 1.0);
			return a.DotProduct(b);
		}

		float DotProductParallel()
		{
			FVector2D a = FVector2D(3.0, 4.0);
			FVector2D b = FVector2D(6.0, 8.0);
			return a.DotProduct(b);
		}

		float DotProductGeneral()
		{
			FVector2D a = FVector2D(2.0, 3.0);
			FVector2D b = FVector2D(4.0, 5.0);
			return a.DotProduct(b);
		}
		)AS");
		asIScriptModule* Module = CompileVector2DExpression(Runtime, TEXT("ASCovFVector2DExpr_DotProduct"), Source);

		{
			const FString RejectedSource = TEXT(R"AS(
				float TryDotOperator()
				{
					FVector2D A = FVector2D(1.0, 0.0);
					FVector2D B = FVector2D(0.0, 1.0);
					return A | B;
				}
				)AS");
			ASSERT_THAT(IsTrue(ExpectVector2DRejection(TEXT("ASCovFVector2DExpr_DotOperatorUnsupported"), RejectedSource,
				{ TEXT("ASCovFVector2DExpr_DotOperatorUnsupported:5:13: invalid-binary-operand-types") }), TEXT("FVector2D dot operator should remain an explicit unsupported boundary")));
		}

		ExpectGlobalReturn<float>(Module, TEXT("float DotProductOrthogonal()"), 0.0f, TEXT("dot product orthogonal vectors"));
		ExpectGlobalReturn<float>(Module, TEXT("float DotProductParallel()"), 50.0f, TEXT("dot product parallel vectors"));
		ExpectGlobalReturn<float>(Module, TEXT("float DotProductGeneral()"), 23.0f, TEXT("dot product general case"));


	}

	// -------------------------------------------------------------------------
	// FVector2D member access: X, Y.
	// -------------------------------------------------------------------------
	void Vector2DMemberAccess()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		float GetX()
		{
			FVector2D v = FVector2D(10.5, 20.5);
			return v.X;
		}

		float GetY()
		{
			FVector2D v = FVector2D(10.5, 20.5);
			return v.Y;
		}

		FVector2D SetX()
		{
			FVector2D v = FVector2D(10.0, 20.0);
			v.X = 100.0;
			return v;
		}

		FVector2D SetY()
		{
			FVector2D v = FVector2D(10.0, 20.0);
			v.Y = 200.0;
			return v;
		}

		FVector2D SetBoth()
		{
			FVector2D v = FVector2D(1.0, 2.0);
			v.X = 99.0;
			v.Y = 88.0;
			return v;
		}
		)AS");
		asIScriptModule* Module = CompileVector2DExpression(Runtime, TEXT("ASCovFVector2DExpr_MemberAccess"), Source);

		ExpectGlobalReturn<float>(Module, TEXT("float GetX()"), 10.5f, TEXT("FVector2D.X getter"));
		ExpectGlobalReturn<float>(Module, TEXT("float GetY()"), 20.5f, TEXT("FVector2D.Y getter"));
		ExpectGlobalReturn<FVector2D>(Module, TEXT("FVector2D SetX()"), FVector2D(100.0, 20.0), TEXT("FVector2D.X setter"));
		ExpectGlobalReturn<FVector2D>(Module, TEXT("FVector2D SetY()"), FVector2D(10.0, 200.0), TEXT("FVector2D.Y setter"));
		ExpectGlobalReturn<FVector2D>(Module, TEXT("FVector2D SetBoth()"), FVector2D(99.0, 88.0), TEXT("FVector2D.X and Y setter"));
	}
};

TEST_CASE("AngelscriptBind.Bindings.Vector2DExpressionCoverage.Vector2DConstruction", "[Bindings][Vector2DExpressionCoverage]")
{
	FBindFixture_RuntimeVector2DExpressionCoverageTests_Vector2DExpressionCoverage_0 FixtureInstance;
	FixtureInstance.Vector2DConstruction();
}
TEST_CASE("AngelscriptBind.Bindings.Vector2DExpressionCoverage.Vector2DArithmeticOperators", "[Bindings][Vector2DExpressionCoverage]")
{
	FBindFixture_RuntimeVector2DExpressionCoverageTests_Vector2DExpressionCoverage_0 FixtureInstance;
	FixtureInstance.Vector2DArithmeticOperators();
}
TEST_CASE("AngelscriptBind.Bindings.Vector2DExpressionCoverage.Vector2DComparisonOperators", "[Bindings][Vector2DExpressionCoverage]")
{
	FBindFixture_RuntimeVector2DExpressionCoverageTests_Vector2DExpressionCoverage_0 FixtureInstance;
	FixtureInstance.Vector2DComparisonOperators();
}
TEST_CASE("AngelscriptBind.Bindings.Vector2DExpressionCoverage.Vector2DDotProduct", "[Bindings][Vector2DExpressionCoverage]")
{
	FBindFixture_RuntimeVector2DExpressionCoverageTests_Vector2DExpressionCoverage_0 FixtureInstance;
	FixtureInstance.Vector2DDotProduct();
}
TEST_CASE("AngelscriptBind.Bindings.Vector2DExpressionCoverage.Vector2DMemberAccess", "[Bindings][Vector2DExpressionCoverage]")
{
	FBindFixture_RuntimeVector2DExpressionCoverageTests_Vector2DExpressionCoverage_0 FixtureInstance;
	FixtureInstance.Vector2DMemberAccess();
}


#endif
