#include "BindTestHarness.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "FunctionLibraries/AngelscriptMathLibrary.h"

#if WITH_ANGELSCRIPT_TESTS

using namespace AngelscriptBoundValueTest;

struct FBindFixture_RuntimeLinearColorExpressionCoverageTests_LinearColorExpressionCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	static asIScriptModule* CompileLinearColorExpression(FRuntimeLiteralFixture& Runtime, const TCHAR* Name, const FString& Source)
	{
		FCompileObservation Observation;
		return Runtime.Compile(FName(Name), FString(Name) + TEXT(".as"), Source, Observation)
			? Runtime.CompiledOwner->GetScriptEngine()->GetModule(TCHAR_TO_UTF8(Name)) : nullptr;
	}


	// Helper
	template <typename T>
	void ExpectGlobalReturn(asIScriptModule* Module, const TCHAR* Declaration, const T& Expected, const TCHAR* Message)
	{
		FBoundValueVmInvoker Invoker(*TestRunner, *Module, Declaration);
		if constexpr (std::is_same_v<T, float>)
		{
			const double Result = Invoker.CallAndReturn<double>(0.0);
			ASSERT_THAT(IsNear(static_cast<double>(Expected), Result, 0.0001, Message));
			return;
		}
		else if constexpr (std::is_same_v<T, bool>
			|| std::is_same_v<T, int32>
			|| std::is_same_v<T, double>)
		{
			const T Result = Invoker.CallAndReturn<T>(T{});
			if constexpr (std::is_floating_point_v<T>)
			{
				ASSERT_THAT(IsNear(Expected, Result, static_cast<T>(0.0001), Message));
			}
			else
			{
				ASSERT_THAT(AreEqual(Expected, Result, Message));
			}
		}
		else
		{
			T Result{};
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result), Message));
			ASSERT_THAT(AreEqual(Expected, Result, Message));
		}
	}

	// Helper for FLinearColor with tolerance
	void ExpectColorNearlyEqual(asIScriptModule* Module, const TCHAR* Declaration, const FLinearColor& Expected, const TCHAR* Message, float Tolerance = 0.0001f)
	{
		FBoundValueVmInvoker Invoker(*TestRunner, *Module, Declaration);
		FLinearColor Result = FLinearColor::Black;
		ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result), Message));
		ASSERT_THAT(IsTrue(Result.Equals(Expected, Tolerance), Message));
	}

	// -------------------------------------------------------------------------
	// FLinearColor construction: default, parameterized, predefined colors.

	bool ExpectLinearColorRejection(const TCHAR* Name, const FString& Source, std::initializer_list<const TCHAR*> Reasons)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		FCompileObservation Observation;
		const bool bCompiled = Runtime.Compile(FName(Name), FString(Name) + TEXT(".as"), Source, Observation);
		TestRunner->AddInfo(FString::Printf(TEXT("OriginalLinearColorExpressionBoundary %s Compiled=%d"), Name, bCompiled));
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

	void LinearColorConstruction()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		FLinearColor ConstructDefault()
		{
			return FLinearColor();
		}

		FLinearColor ConstructFourParams()
		{
			return FLinearColor(0.5, 0.6, 0.7, 0.8);
		}

		FLinearColor ConstructThreeParams()
		{
			return FLinearColor(0.2, 0.4, 0.6);
		}

		FLinearColor ConstructWhite()
		{
			return FLinearColor::White;
		}

		FLinearColor ConstructBlack()
		{
			return FLinearColor::Black;
		}

		FLinearColor ConstructRed()
		{
			return FLinearColor::Red;
		}

		FLinearColor ConstructGreen()
		{
			return FLinearColor::Green;
		}

		FLinearColor ConstructBlue()
		{
			return FLinearColor::Blue;
		}

		FLinearColor ConstructYellow()
		{
			return FLinearColor::Yellow;
		}
		)AS");
		asIScriptModule* Module = CompileLinearColorExpression(Runtime, TEXT("ASCovFLinearColorExpr_Construct"), Source);
		if (!TestRunner->TestNotNull(TEXT("The original FLinearColor expression publishes a module"), Module)) return;
		ASSERT_THAT(IsNotNull(Module, TEXT("FLinearColor construction module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		ExpectGlobalReturn<FLinearColor>(Module, TEXT("FLinearColor ConstructDefault()"), FLinearColor(0, 0, 0, 1), TEXT("FLinearColor() default"));
		ExpectGlobalReturn<FLinearColor>(Module, TEXT("FLinearColor ConstructFourParams()"), FLinearColor(0.5f, 0.6f, 0.7f, 0.8f), TEXT("FLinearColor(R,G,B,A)"));
		ExpectGlobalReturn<FLinearColor>(Module, TEXT("FLinearColor ConstructThreeParams()"), FLinearColor(0.2f, 0.4f, 0.6f, 1.0f), TEXT("FLinearColor(R,G,B) default alpha"));
		ExpectGlobalReturn<FLinearColor>(Module, TEXT("FLinearColor ConstructWhite()"), FLinearColor::White, TEXT("FLinearColor::White"));
		ExpectGlobalReturn<FLinearColor>(Module, TEXT("FLinearColor ConstructBlack()"), FLinearColor::Black, TEXT("FLinearColor::Black"));
		ExpectGlobalReturn<FLinearColor>(Module, TEXT("FLinearColor ConstructRed()"), FLinearColor::Red, TEXT("FLinearColor::Red"));
		ExpectGlobalReturn<FLinearColor>(Module, TEXT("FLinearColor ConstructGreen()"), FLinearColor::Green, TEXT("FLinearColor::Green"));
		ExpectGlobalReturn<FLinearColor>(Module, TEXT("FLinearColor ConstructBlue()"), FLinearColor::Blue, TEXT("FLinearColor::Blue"));
		ExpectGlobalReturn<FLinearColor>(Module, TEXT("FLinearColor ConstructYellow()"), FLinearColor::Yellow, TEXT("FLinearColor::Yellow"));
	}

	// -------------------------------------------------------------------------
	// FLinearColor arithmetic operators: +, -, *, /.
	// -------------------------------------------------------------------------
	void LinearColorArithmeticOperators()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		FLinearColor OpAdd()
		{
			FLinearColor a = FLinearColor(0.1, 0.2, 0.3, 0.4);
			FLinearColor b = FLinearColor(0.5, 0.4, 0.3, 0.2);
			return a + b;
		}

		FLinearColor OpSubtract()
		{
			FLinearColor a = FLinearColor(1.0, 0.8, 0.6, 0.4);
			FLinearColor b = FLinearColor(0.2, 0.3, 0.1, 0.1);
			return a - b;
		}

		FLinearColor OpMultiplyScalar()
		{
			FLinearColor c = FLinearColor(0.2, 0.4, 0.6, 0.8);
			return c * 2.0;
		}

		FLinearColor OpMultiplyColor()
		{
			FLinearColor a = FLinearColor(0.5, 0.5, 0.5, 1.0);
			FLinearColor b = FLinearColor(0.8, 0.6, 0.4, 1.0);
			return a * b;
		}

		FLinearColor OpDivideScalar()
		{
			FLinearColor c = FLinearColor(1.0, 0.8, 0.6, 0.4);
			return c / 2.0;
		}

		FLinearColor OpCompoundAdd()
		{
			FLinearColor c = FLinearColor(0.1, 0.2, 0.3, 0.4);
			c += FLinearColor(0.2, 0.1, 0.1, 0.1);
			return c;
		}

		FLinearColor OpCompoundMultiply()
		{
			FLinearColor c = FLinearColor(0.5, 0.4, 0.3, 0.2);
			c *= 2.0;
			return c;
		}
		)AS");
		asIScriptModule* Module = CompileLinearColorExpression(Runtime, TEXT("ASCovFLinearColorExpr_Arithmetic"), Source);
		if (!TestRunner->TestNotNull(TEXT("The original FLinearColor expression publishes a module"), Module)) return;
		ASSERT_THAT(IsNotNull(Module, TEXT("FLinearColor arithmetic module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		ExpectColorNearlyEqual(Module, TEXT("FLinearColor OpAdd()"), FLinearColor(0.6f, 0.6f, 0.6f, 0.6f), TEXT("color addition"));
		ExpectColorNearlyEqual(Module, TEXT("FLinearColor OpSubtract()"), FLinearColor(0.8f, 0.5f, 0.5f, 0.3f), TEXT("color subtraction"));
		ExpectColorNearlyEqual(Module, TEXT("FLinearColor OpMultiplyScalar()"), FLinearColor(0.4f, 0.8f, 1.2f, 1.6f), TEXT("color * scalar"));
		ExpectColorNearlyEqual(Module, TEXT("FLinearColor OpMultiplyColor()"), FLinearColor(0.4f, 0.3f, 0.2f, 1.0f), TEXT("color * color"));
		ExpectColorNearlyEqual(Module, TEXT("FLinearColor OpDivideScalar()"), FLinearColor(0.5f, 0.4f, 0.3f, 0.2f), TEXT("color / scalar"));
		ExpectColorNearlyEqual(Module, TEXT("FLinearColor OpCompoundAdd()"), FLinearColor(0.3f, 0.3f, 0.4f, 0.5f), TEXT("color += "));
		ExpectColorNearlyEqual(Module, TEXT("FLinearColor OpCompoundMultiply()"), FLinearColor(1.0f, 0.8f, 0.6f, 0.4f), TEXT("color *= "));
	}

	// -------------------------------------------------------------------------
	// FLinearColor comparison operators: ==, !=.
	// -------------------------------------------------------------------------
	void LinearColorComparisonOperators()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		bool OpEquals_True()
		{
			FLinearColor a = FLinearColor(0.5, 0.6, 0.7, 0.8);
			FLinearColor b = FLinearColor(0.5, 0.6, 0.7, 0.8);
			return a == b;
		}

		bool OpEquals_False()
		{
			FLinearColor a = FLinearColor(0.5, 0.6, 0.7, 0.8);
			FLinearColor b = FLinearColor(0.5, 0.6, 0.8, 0.8);
			return a == b;
		}

		bool OpNotEquals_True()
		{
			FLinearColor a = FLinearColor::Red;
			FLinearColor b = FLinearColor::Blue;
			return a != b;
		}

		bool OpNotEquals_False()
		{
			FLinearColor a = FLinearColor::White;
			FLinearColor b = FLinearColor::White;
			return a != b;
		}
		)AS");
		asIScriptModule* Module = CompileLinearColorExpression(Runtime, TEXT("ASCovFLinearColorExpr_Comparison"), Source);
		if (!TestRunner->TestNotNull(TEXT("The original FLinearColor expression publishes a module"), Module)) return;
		ASSERT_THAT(IsNotNull(Module, TEXT("FLinearColor comparison module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		ExpectGlobalReturn<bool>(Module, TEXT("bool OpEquals_True()"), true, TEXT("color == (equal)"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool OpEquals_False()"), false, TEXT("color == (not equal)"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool OpNotEquals_True()"), true, TEXT("color != (not equal)"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool OpNotEquals_False()"), false, TEXT("color != (equal)"));
	}

	// -------------------------------------------------------------------------
	// FLinearColor methods: ToFColor, Desaturate, etc.
	// -------------------------------------------------------------------------
	void LinearColorMethods()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		FColor ToFColorSRGB()
		{
			FLinearColor c = FLinearColor::White;
			return c.ToFColor(true);
		}

		FColor ToFColorLinear()
		{
			FLinearColor c = FLinearColor(1.0, 0.5, 0.0, 1.0);
			return c.ToFColor(false);
		}

		float GetLuminance()
		{
			FLinearColor c = FLinearColor::White;
			return c.GetLuminance();
		}

		FLinearColor LerpColors()
		{
			FLinearColor a = FLinearColor::Black;
			FLinearColor b = FLinearColor::White;
			return FLinearColor::LerpUsingHSV(a, b, 0.5);
		}
		)AS");
		asIScriptModule* Module = CompileLinearColorExpression(Runtime, TEXT("ASCovFLinearColorExpr_Methods"), Source);
		if (!TestRunner->TestNotNull(TEXT("The original FLinearColor expression publishes a module"), Module)) return;
		ASSERT_THAT(IsNotNull(Module, TEXT("FLinearColor methods module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		// ToFColor with sRGB
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FColor ToFColorSRGB()"));
			FColor Result = FColor::Black;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestEqual(TEXT("ToFColor(true) R"), Result.R, (uint8)255);
			TestRunner->TestEqual(TEXT("ToFColor(true) G"), Result.G, (uint8)255);
			TestRunner->TestEqual(TEXT("ToFColor(true) B"), Result.B, (uint8)255);
			TestRunner->TestEqual(TEXT("ToFColor(true) A"), Result.A, (uint8)255);
		}

		// ToFColor without sRGB
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FColor ToFColorLinear()"));
			FColor Result = FColor::Black;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestEqual(TEXT("ToFColor(false) R"), Result.R, (uint8)255);
		}

		// GetLuminance
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("float GetLuminance()"));
			const double Result = Invoker.CallAndReturn<double>(0.0);
			TestRunner->TestTrue(TEXT("GetLuminance of white"), Result > 0.9f);
		}

		// LerpUsingHSV
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FLinearColor LerpColors()"));
			FLinearColor Result = FLinearColor::Black;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			TestRunner->TestTrue(TEXT("LerpUsingHSV produces intermediate color"), Result.R > 0.0f && Result.R < 1.0f);
		}
	}

	void LinearColorUnsupportedMethods()
	{
		const FString Source = TEXT(R"AS(
			FLinearColor TryDesaturate()
			{
				FLinearColor Color = FLinearColor::Red;
				return Color.Desaturate(0.5);
			}
			)AS");
		ASSERT_THAT(IsTrue(ExpectLinearColorRejection(TEXT("ASCovFLinearColorExpr_DesaturateUnsupported"), Source, { TEXT("ASCovFLinearColorExpr_DesaturateUnsupported:4:12: unresolved-member-call:Desaturate") }), TEXT("FLinearColor.Desaturate is not bound on the current AS surface")));
	}

	void FLinearColorAdvancedMethods()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		FLinearColor ClampColor()
		{
			FLinearColor c = FLinearColor(-0.5, 0.25, 1.5, 2.0);
			return c.GetClamped(0.0, 1.0);
		}

		bool EqualsWithinTolerance()
		{
			FLinearColor a = FLinearColor(0.2, 0.4, 0.6, 1.0);
			FLinearColor b = FLinearColor(0.201, 0.399, 0.6, 1.0);
			return a.Equals(b, 0.01);
		}

		bool AlmostBlack()
		{
			FLinearColor c = FLinearColor(0.0, 0.0, 0.0, 1.0);
			return c.IsAlmostBlack();
		}

		float MinComponent()
		{
			FLinearColor c = FLinearColor(0.6, 0.2, 0.9, 0.4);
			return c.GetMin();
		}

		float MaxComponent()
		{
			FLinearColor c = FLinearColor(0.6, 0.2, 0.9, 0.4);
			return c.GetMax();
		}

		FLinearColor RoundTripHSV()
		{
			FLinearColor c = FLinearColor(0.25, 0.5, 0.75, 1.0);
			return c.LinearRGBToHSV().HSVToLinearRGB();
		}

		FLinearColor MakeHexSRGB()
		{
			return FLinearColor::MakeFromHex(0xFFFFFFFF, true);
		}

		FLinearColor MakeHexLinear()
		{
			return FLinearColor::MakeFromHex(0xFFFFFFFF, false);
		}

		FLinearColor ConstructFromFColor()
		{
			FColor c = FColor(255, 0, 0, 255);
			return FLinearColor(c);
		}

		FLinearColor ReinterpretFromFColor()
		{
			FColor c = FColor(0, 255, 0, 255);
			return c.ReinterpretAsLinear();
		}
		)AS");
		asIScriptModule* Module = CompileLinearColorExpression(Runtime, TEXT("ASCovFLinearColorExpr_AdvancedMethods"), Source);
		if (!TestRunner->TestNotNull(TEXT("The original FLinearColor expression publishes a module"), Module)) return;
		ASSERT_THAT(IsNotNull(Module, TEXT("FLinearColor advanced method module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		ExpectColorNearlyEqual(Module, TEXT("FLinearColor ClampColor()"), FLinearColor(0.0f, 0.25f, 1.0f, 1.0f), TEXT("FLinearColor.GetClamped()"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool EqualsWithinTolerance()"), true, TEXT("FLinearColor.Equals(tolerance)"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool AlmostBlack()"), true, TEXT("FLinearColor.IsAlmostBlack()"));
		ExpectGlobalReturn<float>(Module, TEXT("float MinComponent()"), 0.2f, TEXT("FLinearColor.GetMin()"));
		ExpectGlobalReturn<float>(Module, TEXT("float MaxComponent()"), 0.9f, TEXT("FLinearColor.GetMax()"));
		ExpectColorNearlyEqual(Module, TEXT("FLinearColor RoundTripHSV()"), FLinearColor(0.25f, 0.5f, 0.75f, 1.0f), TEXT("LinearRGBToHSV().HSVToLinearRGB()"), 0.01f);

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FLinearColor MakeHexSRGB()"));
			FLinearColor Result = FLinearColor::Black;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result), TEXT("MakeFromHex(true) should execute")));
			ASSERT_THAT(IsTrue(Result.R > 0.99f && Result.G > 0.99f && Result.B > 0.99f && Result.A > 0.99f, TEXT("MakeFromHex(true) should produce opaque white")));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FLinearColor MakeHexLinear()"));
			FLinearColor Result = FLinearColor::Black;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result), TEXT("MakeFromHex(false) should execute")));
			ASSERT_THAT(IsTrue(Result.R > 0.99f && Result.G > 0.99f && Result.B > 0.99f && Result.A > 0.99f, TEXT("MakeFromHex(false) should reinterpret opaque white")));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FLinearColor ConstructFromFColor()"));
			FLinearColor Result = FLinearColor::Black;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result), TEXT("FLinearColor(FColor) should execute")));
			ASSERT_THAT(IsTrue(Result.R > 0.99f && Result.G < 0.01f && Result.B < 0.01f && Result.A > 0.99f, TEXT("FLinearColor(FColor) should convert opaque red")));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FLinearColor ReinterpretFromFColor()"));
			FLinearColor Result = FLinearColor::Black;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result), TEXT("FColor.ReinterpretAsLinear should execute")));
			ASSERT_THAT(IsTrue(Result.G > 0.99f && Result.R < 0.01f && Result.B < 0.01f && Result.A > 0.99f, TEXT("FColor.ReinterpretAsLinear should produce opaque green")));
		}
	}

	// -------------------------------------------------------------------------
	// FLinearColor member access: R, G, B, A.
	// -------------------------------------------------------------------------
	void LinearColorMemberAccess()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		float GetR()
		{
			FLinearColor c = FLinearColor(0.1, 0.2, 0.3, 0.4);
			return c.R;
		}

		float GetG()
		{
			FLinearColor c = FLinearColor(0.1, 0.2, 0.3, 0.4);
			return c.G;
		}

		float GetB()
		{
			FLinearColor c = FLinearColor(0.1, 0.2, 0.3, 0.4);
			return c.B;
		}

		float GetA()
		{
			FLinearColor c = FLinearColor(0.1, 0.2, 0.3, 0.4);
			return c.A;
		}

		FLinearColor SetR()
		{
			FLinearColor c = FLinearColor(0.1, 0.2, 0.3, 0.4);
			c.R = 0.9;
			return c;
		}

		FLinearColor SetG()
		{
			FLinearColor c = FLinearColor(0.1, 0.2, 0.3, 0.4);
			c.G = 0.8;
			return c;
		}

		FLinearColor SetB()
		{
			FLinearColor c = FLinearColor(0.1, 0.2, 0.3, 0.4);
			c.B = 0.7;
			return c;
		}

		FLinearColor SetA()
		{
			FLinearColor c = FLinearColor(0.1, 0.2, 0.3, 0.4);
			c.A = 1.0;
			return c;
		}
		)AS");
		asIScriptModule* Module = CompileLinearColorExpression(Runtime, TEXT("ASCovFLinearColorExpr_MemberAccess"), Source);
		if (!TestRunner->TestNotNull(TEXT("The original FLinearColor expression publishes a module"), Module)) return;
		ASSERT_THAT(IsNotNull(Module, TEXT("FLinearColor member access module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		ExpectGlobalReturn<float>(Module, TEXT("float GetR()"), 0.1f, TEXT("FLinearColor.R getter"));
		ExpectGlobalReturn<float>(Module, TEXT("float GetG()"), 0.2f, TEXT("FLinearColor.G getter"));
		ExpectGlobalReturn<float>(Module, TEXT("float GetB()"), 0.3f, TEXT("FLinearColor.B getter"));
		ExpectGlobalReturn<float>(Module, TEXT("float GetA()"), 0.4f, TEXT("FLinearColor.A getter"));
		ExpectColorNearlyEqual(Module, TEXT("FLinearColor SetR()"), FLinearColor(0.9f, 0.2f, 0.3f, 0.4f), TEXT("FLinearColor.R setter"));
		ExpectColorNearlyEqual(Module, TEXT("FLinearColor SetG()"), FLinearColor(0.1f, 0.8f, 0.3f, 0.4f), TEXT("FLinearColor.G setter"));
		ExpectColorNearlyEqual(Module, TEXT("FLinearColor SetB()"), FLinearColor(0.1f, 0.2f, 0.7f, 0.4f), TEXT("FLinearColor.B setter"));
		ExpectColorNearlyEqual(Module, TEXT("FLinearColor SetA()"), FLinearColor(0.1f, 0.2f, 0.3f, 1.0f), TEXT("FLinearColor.A setter"));
	}

	void CompoundAssignmentResultsAreIndependentColors()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(
			"bool VerifyCompoundResults() {\n"
			"  FLinearColor Color(0.125, 0.25, 0.5, 0.25);\n"
			"  FLinearColor Added = (Color += FLinearColor(0.125, 0.25, 0.125, 0.25));\n"
			"  FLinearColor Scaled = (Color *= 2.0);\n"
			"  bool ValuesMatch = Added.Equals(FLinearColor(0.25, 0.5, 0.625, 0.5), 0.001)\n"
			"    && Scaled.Equals(FLinearColor(0.5, 1.0, 1.25, 1.0), 0.001);\n"
			"  Added.R = 0.0;\n"
			"  Scaled.G = 0.0;\n"
			"  return ValuesMatch && Color.Equals(FLinearColor(0.5, 1.0, 1.25, 1.0), 0.001);\n"
			"}");
		asIScriptModule* Module = CompileLinearColorExpression(Runtime, TEXT("LinearColorCompoundResults"), Source);
		ASSERT_THAT(IsNotNull(Module));
		if (!Module) return;
		ExpectGlobalReturn<bool>(Module, TEXT("bool VerifyCompoundResults()"), true,
			TEXT("Color compound assignment mutates the receiver and returns an independent color"));
	}
};

TEST_CASE("AngelscriptBind.Bindings.LinearColorExpressionCoverage.LinearColorConstruction", "[Bindings][LinearColorExpressionCoverage]")
{
	FBindFixture_RuntimeLinearColorExpressionCoverageTests_LinearColorExpressionCoverage_0 FixtureInstance;
	FixtureInstance.LinearColorConstruction();
}
TEST_CASE("AngelscriptBind.Bindings.LinearColorExpressionCoverage.LinearColorArithmeticOperators", "[Bindings][LinearColorExpressionCoverage]")
{
	FBindFixture_RuntimeLinearColorExpressionCoverageTests_LinearColorExpressionCoverage_0 FixtureInstance;
	FixtureInstance.LinearColorArithmeticOperators();
}
TEST_CASE("AngelscriptBind.Bindings.LinearColorExpressionCoverage.LinearColorComparisonOperators", "[Bindings][LinearColorExpressionCoverage]")
{
	FBindFixture_RuntimeLinearColorExpressionCoverageTests_LinearColorExpressionCoverage_0 FixtureInstance;
	FixtureInstance.LinearColorComparisonOperators();
}
TEST_CASE("AngelscriptBind.Bindings.LinearColorExpressionCoverage.LinearColorMethods", "[Bindings][LinearColorExpressionCoverage]")
{
	FBindFixture_RuntimeLinearColorExpressionCoverageTests_LinearColorExpressionCoverage_0 FixtureInstance;
	FixtureInstance.LinearColorMethods();
}
TEST_CASE("AngelscriptBind.Bindings.LinearColorExpressionCoverage.LinearColorUnsupportedMethods", "[Bindings][LinearColorExpressionCoverage]")
{
	FBindFixture_RuntimeLinearColorExpressionCoverageTests_LinearColorExpressionCoverage_0 FixtureInstance;
	FixtureInstance.LinearColorUnsupportedMethods();
}
TEST_CASE("AngelscriptBind.Bindings.LinearColorExpressionCoverage.FLinearColorAdvancedMethods", "[Bindings][LinearColorExpressionCoverage]")
{
	FBindFixture_RuntimeLinearColorExpressionCoverageTests_LinearColorExpressionCoverage_0 FixtureInstance;
	FixtureInstance.FLinearColorAdvancedMethods();
}
TEST_CASE("AngelscriptBind.Bindings.LinearColorExpressionCoverage.LinearColorMemberAccess", "[Bindings][LinearColorExpressionCoverage]")
{
	FBindFixture_RuntimeLinearColorExpressionCoverageTests_LinearColorExpressionCoverage_0 FixtureInstance;
	FixtureInstance.LinearColorMemberAccess();
}
TEST_CASE("AngelscriptBind.Bindings.LinearColorExpressionCoverage.CompoundAssignmentResultsAreIndependentColors", "[Bindings][LinearColorExpressionCoverage]")
{
	FBindFixture_RuntimeLinearColorExpressionCoverageTests_LinearColorExpressionCoverage_0 FixtureInstance;
	FixtureInstance.CompoundAssignmentResultsAreIndependentColors();
}


#endif
