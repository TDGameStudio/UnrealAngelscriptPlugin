#include "BindTestHarness.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "FunctionLibraries/AngelscriptMathLibrary.h"

#if WITH_ANGELSCRIPT_TESTS

using namespace AngelscriptBoundValueTest;

struct FBindFixture_RuntimeRotatorExpressionCoverageTests_RotatorExpressionCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	static asIScriptModule* CompileRotatorExpression(FRuntimeLiteralFixture& Runtime, const TCHAR* Name, const FString& Source)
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
			T Result{};
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			ASSERT_THAT(AreEqual(Expected, Result, Message));
		}
	}

	void ExpectVectorNearlyEqual(asIScriptModule* Module, const TCHAR* Declaration, const FVector& Expected, const TCHAR* Message, double Tolerance = 0.0001)
	{
		ASSERT_THAT(IsNotNull(Module));
		if (!Module) return;
		FBoundValueVmInvoker Invoker(*TestRunner, *Module, Declaration);
		FVector Actual = FVector::ZeroVector;
		ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Actual)));
		ASSERT_THAT(IsTrue(Actual.Equals(Expected, Tolerance), Message));
	}

	bool ExpectRotatorRejection(const TCHAR* Name, const FString& Source, std::initializer_list<const TCHAR*> Reasons)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		FCompileObservation Observation;
		const bool bCompiled = Runtime.Compile(FName(Name), FString(Name) + TEXT(".as"), Source, Observation);
		TestRunner->AddInfo(FString::Printf(TEXT("OriginalRotatorExpressionBoundary %s Compiled=%d"), Name, bCompiled));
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

	void ExpectRotatorVmException(asIScriptModule* Module, const TCHAR* Declaration, const TCHAR* Reason)
	{
		ASSERT_THAT(IsNotNull(Module));
		if (!Module) return;
		auto* Entry = FindOriginalGlobal(*Module, Declaration);
		auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(Module->GetEngine());
		ASSERT_THAT(IsNotNull(Entry));
		ASSERT_THAT(IsNotNull(Owner));
		if (!Owner || !Entry) return;
		FAngelscriptEngineScope Scope(*Owner);
		asIScriptContext* Context = Module->GetEngine()->CreateContext();
		ASSERT_THAT(IsNotNull(Context));
		if (!Context) return;
		ON_SCOPE_EXIT { Context->Release(); };
		ASSERT_THAT(AreEqual(int32(asSUCCESS), Context->Prepare(Entry)));
		const int32 Status = Context->Execute();
		const char* Error = Context->GetExceptionString();
		const int32 Line = Context->GetExceptionLineNumber();
		TestRunner->AddInfo(FString::Printf(TEXT("RotatorExpressionException %s Status=%d Line=%d Error=%s"), Declaration, Status, Line, UTF8_TO_TCHAR(Error ? Error : "")));
		ASSERT_THAT(AreEqual(int32(asEXECUTION_EXCEPTION), Status));
		ASSERT_THAT(IsTrue(Error && FString(UTF8_TO_TCHAR(Error)).Contains(Reason, ESearchCase::CaseSensitive)));
		ASSERT_THAT(IsTrue(Line > 0));
	}

	void RotatorConstruction()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		FRotator ConstructDefault()
		{
			return FRotator();
		}

		FRotator ConstructThreeParams()
		{
			return FRotator(10, 20, 30);
		}

		FRotator ConstructZeroRotator()
		{
			return FRotator::ZeroRotator;
		}

		FRotator ConstructPitchOnly()
		{
			return FRotator(45, 0, 0);
		}

		FRotator ConstructYawOnly()
		{
			return FRotator(0, 90, 0);
		}

		FRotator ConstructRollOnly()
		{
			return FRotator(0, 0, 180);
		}
		)AS");
		asIScriptModule* Module = CompileRotatorExpression(Runtime, TEXT("ASCovFRotatorExpr_Construct"), Source);
		if (!TestRunner->TestNotNull(TEXT("The original FRotator expression publishes a module"), Module)) return;
		ASSERT_THAT(IsNotNull(Module, TEXT("FRotator construction module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		ExpectGlobalReturn<FRotator>(Module, TEXT("FRotator ConstructDefault()"), FRotator::ZeroRotator, TEXT("FRotator() default"));
		ExpectGlobalReturn<FRotator>(Module, TEXT("FRotator ConstructThreeParams()"), FRotator(10, 20, 30), TEXT("FRotator(10,20,30)"));
		ExpectGlobalReturn<FRotator>(Module, TEXT("FRotator ConstructZeroRotator()"), FRotator::ZeroRotator, TEXT("FRotator::ZeroRotator"));
		ExpectGlobalReturn<FRotator>(Module, TEXT("FRotator ConstructPitchOnly()"), FRotator(45, 0, 0), TEXT("FRotator pitch only"));
		ExpectGlobalReturn<FRotator>(Module, TEXT("FRotator ConstructYawOnly()"), FRotator(0, 90, 0), TEXT("FRotator yaw only"));
		ExpectGlobalReturn<FRotator>(Module, TEXT("FRotator ConstructRollOnly()"), FRotator(0, 0, 180), TEXT("FRotator roll only"));
	}

	// -------------------------------------------------------------------------
	// FRotator arithmetic operators: +, -, *.
	// -------------------------------------------------------------------------
	void RotatorArithmeticOperators()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		FRotator OpAdd()
		{
			FRotator a = FRotator(10, 20, 30);
			FRotator b = FRotator(5, 10, 15);
			return a + b;
		}

		FRotator OpSubtract()
		{
			FRotator a = FRotator(100, 200, 300);
			FRotator b = FRotator(10, 20, 30);
			return a - b;
		}

		FRotator OpMultiplyScalar()
		{
			FRotator r = FRotator(10, 20, 30);
			return r * 2.0;
		}

		FRotator OpCompoundAdd()
		{
			FRotator r = FRotator(10, 20, 30);
			r += FRotator(5, 5, 5);
			return r;
		}

		FRotator OpCompoundSubtract()
		{
			FRotator r = FRotator(100, 100, 100);
			r -= FRotator(10, 20, 30);
			return r;
		}

		FRotator OpCompoundMultiply()
		{
			FRotator r = FRotator(10, 20, 30);
			r *= 3.0;
			return r;
		}
		)AS");
		asIScriptModule* Module = CompileRotatorExpression(Runtime, TEXT("ASCovFRotatorExpr_Arithmetic"), Source);
		if (!TestRunner->TestNotNull(TEXT("The original FRotator expression publishes a module"), Module)) return;
		ASSERT_THAT(IsNotNull(Module, TEXT("FRotator arithmetic module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		ExpectGlobalReturn<FRotator>(Module, TEXT("FRotator OpAdd()"), FRotator(15, 30, 45), TEXT("rotator addition"));
		ExpectGlobalReturn<FRotator>(Module, TEXT("FRotator OpSubtract()"), FRotator(90, 180, 270), TEXT("rotator subtraction"));
		ExpectGlobalReturn<FRotator>(Module, TEXT("FRotator OpMultiplyScalar()"), FRotator(20, 40, 60), TEXT("rotator * scalar"));
		ExpectGlobalReturn<FRotator>(Module, TEXT("FRotator OpCompoundAdd()"), FRotator(15, 25, 35), TEXT("rotator += "));
		ExpectGlobalReturn<FRotator>(Module, TEXT("FRotator OpCompoundSubtract()"), FRotator(90, 80, 70), TEXT("rotator -= "));
		ExpectGlobalReturn<FRotator>(Module, TEXT("FRotator OpCompoundMultiply()"), FRotator(30, 60, 90), TEXT("rotator *= "));
	}

	void RotatorUnsupportedOperators()
	{
		const FString Source = TEXT(R"AS(
			FRotator TryNegate()
			{
				FRotator Rotator = FRotator(10, 20, 30);
				return -Rotator;
			}
			)AS");
		ASSERT_THAT(IsTrue(ExpectRotatorRejection(TEXT("ASCovFRotatorExpr_UnaryNegateUnsupported"), Source, { TEXT("ASCovFRotatorExpr_UnaryNegateUnsupported:4:12: invalid-unary-operand-type") }), TEXT("FRotator unary negation is not bound on the current AS surface")));
	}

	// -------------------------------------------------------------------------
	// FRotator comparison operators: ==, !=.
	// -------------------------------------------------------------------------
	void RotatorComparisonOperators()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		bool OpEquals_True()
		{
			FRotator a = FRotator(10, 20, 30);
			FRotator b = FRotator(10, 20, 30);
			return a == b;
		}

		bool OpEquals_False()
		{
			FRotator a = FRotator(10, 20, 30);
			FRotator b = FRotator(40, 50, 60);
			return a == b;
		}

		bool OpNotEquals_True()
		{
			FRotator a = FRotator(10, 20, 30);
			FRotator b = FRotator(40, 50, 60);
			return a != b;
		}

		bool OpNotEquals_False()
		{
			FRotator a = FRotator(10, 20, 30);
			FRotator b = FRotator(10, 20, 30);
			return a != b;
		}
		)AS");
		asIScriptModule* Module = CompileRotatorExpression(Runtime, TEXT("ASCovFRotatorExpr_Comparison"), Source);
		if (!TestRunner->TestNotNull(TEXT("The original FRotator expression publishes a module"), Module)) return;
		ASSERT_THAT(IsNotNull(Module, TEXT("FRotator comparison module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		ExpectGlobalReturn<bool>(Module, TEXT("bool OpEquals_True()"), true, TEXT("rotator == (equal)"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool OpEquals_False()"), false, TEXT("rotator == (not equal)"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool OpNotEquals_True()"), true, TEXT("rotator != (not equal)"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool OpNotEquals_False()"), false, TEXT("rotator != (equal)"));
	}

	// -------------------------------------------------------------------------
	// FRotator member access: Pitch, Yaw, Roll.
	// -------------------------------------------------------------------------
	void RotatorMemberAccess()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		float GetPitch()
		{
			FRotator r = FRotator(10, 20, 30);
			return r.Pitch;
		}

		float GetYaw()
		{
			FRotator r = FRotator(10, 20, 30);
			return r.Yaw;
		}

		float GetRoll()
		{
			FRotator r = FRotator(10, 20, 30);
			return r.Roll;
		}

		FRotator SetPitch()
		{
			FRotator r = FRotator(10, 20, 30);
			r.Pitch = 45;
			return r;
		}

		FRotator SetYaw()
		{
			FRotator r = FRotator(10, 20, 30);
			r.Yaw = 90;
			return r;
		}

		FRotator SetRoll()
		{
			FRotator r = FRotator(10, 20, 30);
			r.Roll = 180;
			return r;
		}
		)AS");
		asIScriptModule* Module = CompileRotatorExpression(Runtime, TEXT("ASCovFRotatorExpr_MemberAccess"), Source);
		if (!TestRunner->TestNotNull(TEXT("The original FRotator expression publishes a module"), Module)) return;
		ASSERT_THAT(IsNotNull(Module, TEXT("FRotator member access module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		ExpectGlobalReturn<float>(Module, TEXT("float GetPitch()"), 10.0f, TEXT("FRotator.Pitch getter"));
		ExpectGlobalReturn<float>(Module, TEXT("float GetYaw()"), 20.0f, TEXT("FRotator.Yaw getter"));
		ExpectGlobalReturn<float>(Module, TEXT("float GetRoll()"), 30.0f, TEXT("FRotator.Roll getter"));
		ExpectGlobalReturn<FRotator>(Module, TEXT("FRotator SetPitch()"), FRotator(45, 20, 30), TEXT("FRotator.Pitch setter"));
		ExpectGlobalReturn<FRotator>(Module, TEXT("FRotator SetYaw()"), FRotator(10, 90, 30), TEXT("FRotator.Yaw setter"));
		ExpectGlobalReturn<FRotator>(Module, TEXT("FRotator SetRoll()"), FRotator(10, 20, 180), TEXT("FRotator.Roll setter"));
	}

	// -------------------------------------------------------------------------
	// FRotator methods: Normalize, Clamp, GetNormalized.
	// -------------------------------------------------------------------------
	void RotatorNormalizationMethods()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		FRotator NormalizeRotator()
		{
			FRotator r = FRotator(400, 720, -400);
			return r.GetNormalized();
		}

		FRotator ClampRotator()
		{
			FRotator r = FRotator(100, 200, 100);
			return r.Clamp();
		}

		bool IsZero()
		{
			FRotator r = FRotator::ZeroRotator;
			return r.IsZero();
		}

		bool IsNearlyZero()
		{
			FRotator r = FRotator(0.000001, 0.000001, 0.000001);
			return r.IsNearlyZero();
		}
		)AS");
		asIScriptModule* Module = CompileRotatorExpression(Runtime, TEXT("ASCovFRotatorExpr_Normalize"), Source);
		if (!TestRunner->TestNotNull(TEXT("The original FRotator expression publishes a module"), Module)) return;
		ASSERT_THAT(IsNotNull(Module, TEXT("FRotator normalization module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		// Normalize - angles should be in [-180, 180] range
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FRotator NormalizeRotator()"));
			FRotator Result = FRotator::ZeroRotator;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			// 400 -> 40, 720 -> 0, -400 -> -40
			TestRunner->TestTrue(TEXT("FRotator GetNormalized"), Result.Equals(FRotator(40, 0, -40), 0.001));
		}

		// Clamp
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FRotator ClampRotator()"));
			FRotator Result = FRotator::ZeroRotator;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			ASSERT_THAT(IsTrue(Result.Equals(FRotator(100, 200, 100).Clamp(), 0.001), TEXT("FRotator Clamp")));
		}

		ExpectGlobalReturn<bool>(Module, TEXT("bool IsZero()"), true, TEXT("rotator IsZero()"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool IsNearlyZero()"), true, TEXT("rotator IsNearlyZero()"));
	}

	// -------------------------------------------------------------------------
	// FRotator conversion methods: Vector, Quaternion, Euler.
	// -------------------------------------------------------------------------
	void RotatorConversionMethods()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		FVector RotatorToVector()
		{
			FRotator r = FRotator(0, 0, 0);
			return r.Vector();
		}

		FQuat RotatorToQuaternion()
		{
			FRotator r = FRotator(0, 90, 0);
			return r.Quaternion();
		}

		FVector RotatorEuler()
		{
			FRotator r = FRotator(10, 20, 30);
			return r.Euler();
		}

		FVector RotateVector()
		{
			FRotator r = FRotator(0, 90, 0);
			FVector v = FVector(1, 0, 0);
			return r.RotateVector(v);
		}

		FVector UnrotateVector()
		{
			FRotator r = FRotator(0, 90, 0);
			FVector v = FVector(0, 1, 0);
			return r.UnrotateVector(v);
		}
		)AS");
		asIScriptModule* Module = CompileRotatorExpression(Runtime, TEXT("ASCovFRotatorExpr_Conversion"), Source);
		if (!TestRunner->TestNotNull(TEXT("The original FRotator expression publishes a module"), Module)) return;
		ASSERT_THAT(IsNotNull(Module, TEXT("FRotator conversion module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		// Vector() - forward direction
		ExpectVectorNearlyEqual(Module, TEXT("FVector RotatorToVector()"), FVector::ForwardVector, TEXT("FRotator.Vector()"), 0.01);

		// Quaternion()
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FQuat RotatorToQuaternion()"));
			FQuat Result = FQuat::Identity;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			FQuat Expected = FRotator(0, 90, 0).Quaternion();
			TestRunner->TestTrue(TEXT("FRotator.Quaternion()"), Result.Equals(Expected, 0.001));
		}

		// Euler()
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FVector RotatorEuler()"));
			FVector Result = FVector::ZeroVector;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			FVector Expected = FRotator(10, 20, 30).Euler();
			TestRunner->TestTrue(TEXT("FRotator.Euler()"), Result.Equals(Expected, 0.001));
		}

		// RotateVector()
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FVector RotateVector()"));
			FVector Result = FVector::ZeroVector;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			FVector Expected = FRotator(0, 90, 0).RotateVector(FVector(1, 0, 0));
			TestRunner->TestTrue(TEXT("FRotator.RotateVector()"), Result.Equals(Expected, 0.01));
		}

		// UnrotateVector()
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FVector UnrotateVector()"));
			FVector Result = FVector::ZeroVector;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			FVector Expected = FRotator(0, 90, 0).UnrotateVector(FVector(0, 1, 0));
			TestRunner->TestTrue(TEXT("FRotator.UnrotateVector()"), Result.Equals(Expected, 0.01));
		}
	}

	// -------------------------------------------------------------------------
	// FRotator static methods: MakeFromEuler, Lerp.
	// -------------------------------------------------------------------------
	void RotatorStaticMethods()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		FRotator MakeFromEuler()
		{
			FVector euler = FVector(10, 20, 30);
			return FRotator::MakeFromEuler(euler);
		}

		)AS");
		asIScriptModule* Module = CompileRotatorExpression(Runtime, TEXT("ASCovFRotatorExpr_Static"), Source);
		if (!TestRunner->TestNotNull(TEXT("The original FRotator expression publishes a module"), Module)) return;
		ASSERT_THAT(IsNotNull(Module, TEXT("FRotator static method module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		// MakeFromEuler
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FRotator MakeFromEuler()"));
			FRotator Result = FRotator::ZeroRotator;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			FRotator Expected = FRotator::MakeFromEuler(FVector(10, 20, 30));
			TestRunner->TestTrue(TEXT("FRotator::MakeFromEuler()"), Result.Equals(Expected, 0.001));
		}
	}

	void RotatorUnsupportedStaticMethods()
	{
		const FString Source = TEXT(R"AS(
			FRotator TryLerp()
			{
				FRotator A = FRotator(0, 0, 0);
				FRotator B = FRotator(90, 90, 90);
				return FRotator::Lerp(A, B, 0.5);
			}
			)AS");
		ASSERT_THAT(IsTrue(ExpectRotatorRejection(TEXT("ASCovFRotatorExpr_LerpUnsupported"), Source, { TEXT("ASCovFRotatorExpr_LerpUnsupported:5:12: unresolved call 'FRotator::Lerp'") }), TEXT("FRotator::Lerp is not bound on the current AS surface")));
	}

	void RotatorDeclarationsAndConfirmedMethods()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		const FRotator GlobalConstRotator = FRotator::ZeroRotator;

		float LocalDefaultIsZero()
		{
			FRotator r;
			return r.Pitch + r.Yaw + r.Roll;
		}

		float LocalScalarConstructorSum()
		{
			FRotator r = FRotator(7);
			return r.Pitch + r.Yaw + r.Roll;
		}

		float LocalCopyConstructorSum()
		{
			FRotator Source = FRotator(1, 2, 3);
			FRotator Copy = FRotator(Source);
			return Copy.Pitch + Copy.Yaw + Copy.Roll;
		}

		float LocalConstValue()
		{
			const FRotator r = FRotator(10, 20, 30);
			return r.Pitch + r.Yaw + r.Roll;
		}

		float GlobalConstValue()
		{
			return GlobalConstRotator.Pitch + GlobalConstRotator.Yaw + GlobalConstRotator.Roll;
		}

		FRotator NormalizeMutates()
		{
			FRotator r = FRotator(0, 450, 0);
			r.Normalize();
			return r;
		}

		FRotator InverseRotator()
		{
			return FRotator(0, 90, 0).GetInverse();
		}

		float AxisHelpers()
		{
			return FRotator::NormalizeAxis(450) + FRotator::ClampAxis(-90);
		}

		bool WindingAndRemainder()
		{
			FRotator Winding;
			FRotator Remainder;
			FRotator(0, 450, 0).GetWindingAndRemainder(Winding, Remainder);
			return Winding.Equals(FRotator(0, 360, 0), 0.001) && Remainder.Equals(FRotator(0, 90, 0), 0.001);
		}

		float ManhattanDistance()
		{
			return FRotator(10, 20, 30).GetManhattanDistance(FRotator(5, 5, 5));
		}

		FVector RightVector()
		{
			return FRotator(0, 0, 0).GetRightVector();
		}

		FVector UpVector()
		{
			return FRotator(0, 0, 0).GetUpVector();
		}

		bool DeltaRoundTrip()
		{
			FRotator Origin = FRotator::ZeroRotator;
			FRotator Target = FRotator(0, 90, 0);
			FRotator Delta = FRotator::GetDelta(Origin, Target);
			return FRotator::ApplyDelta(Origin, Delta).Equals(Target, 0.05);
		}

		bool RelativeRoundTrip()
		{
			FRotator Parent = FRotator(0, 30, 0);
			FRotator Child = FRotator(0, 75, 0);
			FRotator Relative = FRotator::GetRelative(Parent, Child);
			return FRotator::ApplyRelative(Parent, Relative).Equals(Child, 0.05);
		}

		class FPlainRotatorHolder
		{
			FRotator Value;

			FPlainRotatorHolder()
			{
				Value = FRotator(2, 4, 6);
			}
		}

		int PlainClassMemberValueRaisesBoundary()
		{
			FPlainRotatorHolder Holder;
			return Holder.Value.Pitch + Holder.Value.Yaw + Holder.Value.Roll;
		}
		)AS");
		asIScriptModule* Module = CompileRotatorExpression(Runtime, TEXT("ASCovFRotatorExpr_DeclarationsMethods"), Source);
		if (!TestRunner->TestNotNull(TEXT("The original FRotator expression publishes a module"), Module)) return;
		ASSERT_THAT(IsNotNull(Module, TEXT("FRotator declaration/method module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("float LocalDefaultIsZero()"));
			ASSERT_THAT(IsNear(0.0, Invoker.CallAndReturn<double>(-1.0), 0.01, TEXT("FRotator local default declaration should be zero")));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("float LocalScalarConstructorSum()"));
			ASSERT_THAT(IsNear(21.0, Invoker.CallAndReturn<double>(-1.0), 0.01, TEXT("FRotator scalar constructor should fill all components")));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("float LocalCopyConstructorSum()"));
			ASSERT_THAT(IsNear(6.0, Invoker.CallAndReturn<double>(-1.0), 0.01, TEXT("FRotator copy constructor should preserve components")));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("float LocalConstValue()"));
			ASSERT_THAT(IsNear(60.0, Invoker.CallAndReturn<double>(-1.0), 0.01, TEXT("FRotator local const declaration should expose members")));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("float GlobalConstValue()"));
			ASSERT_THAT(IsNear(0.0, Invoker.CallAndReturn<double>(-1.0), 0.01, TEXT("FRotator global const declaration should expose members")));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FRotator NormalizeMutates()"));
			FRotator Result = FRotator::ZeroRotator;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result), TEXT("NormalizeMutates should execute")));
			ASSERT_THAT(IsTrue(Result.Equals(FRotator(0, 90, 0), 0.001), TEXT("FRotator.Normalize() should mutate in place")));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FRotator InverseRotator()"));
			FRotator Result = FRotator::ZeroRotator;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result), TEXT("InverseRotator should execute")));
			ASSERT_THAT(IsTrue(Result.Equals(FRotator(0, 90, 0).GetInverse(), 0.001), TEXT("FRotator.GetInverse() should match native inverse")));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("float AxisHelpers()"));
			ASSERT_THAT(IsNear(360.0, Invoker.CallAndReturn<double>(-1.0), 0.01, TEXT("FRotator axis helpers should normalize and clamp angles")));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("bool WindingAndRemainder()"));
			ASSERT_THAT(IsTrue(Invoker.CallAndReturn<bool>(false), TEXT("FRotator.GetWindingAndRemainder() should populate out rotators")));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("float ManhattanDistance()"));
			ASSERT_THAT(IsNear(45.0, Invoker.CallAndReturn<double>(-1.0), 0.01, TEXT("FRotator.GetManhattanDistance() should sum component deltas")));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FVector RightVector()"));
			FVector Result = FVector::ZeroVector;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result), TEXT("RightVector should execute")));
			ASSERT_THAT(IsTrue(Result.Equals(FVector::RightVector, 0.001), TEXT("FRotator.GetRightVector() should expose right axis")));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FVector UpVector()"));
			FVector Result = FVector::ZeroVector;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result), TEXT("UpVector should execute")));
			ASSERT_THAT(IsTrue(Result.Equals(FVector::UpVector, 0.001), TEXT("FRotator.GetUpVector() should expose up axis")));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("bool DeltaRoundTrip()"));
			ASSERT_THAT(IsTrue(Invoker.CallAndReturn<bool>(false), TEXT("FRotator GetDelta/ApplyDelta should round-trip")));
		}
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("bool RelativeRoundTrip()"));
			ASSERT_THAT(IsTrue(Invoker.CallAndReturn<bool>(false), TEXT("FRotator GetRelative/ApplyRelative should round-trip")));
		}
		ExpectRotatorVmException(Module, TEXT("int PlainClassMemberValueRaisesBoundary()"), TEXT("Null pointer access"));
	}

	void DeltaAndRelativeUseDistinctCompositionOrders()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(
			"FRotator GetWorldDelta(FRotator A, FRotator B) { return FRotator::GetDelta(A, B); }\n"
			"FRotator ApplyWorldDelta(FRotator A, FRotator B) { return FRotator::ApplyDelta(A, B); }\n"
			"FRotator GetLocalRotation(FRotator A, FRotator B) { return FRotator::GetRelative(A, B); }\n"
			"FRotator ApplyLocalRotation(FRotator A, FRotator B) { return FRotator::ApplyRelative(A, B); }");
		asIScriptModule* Module = CompileRotatorExpression(Runtime, TEXT("RotatorCompositionOrder"), Source);
		ASSERT_THAT(IsNotNull(Module));
		if (!Module) return;

		FRotator Parent(20.0, 35.0, -10.0);
		FRotator Other(-25.0, 15.0, 45.0);
		const FRotator Delta = UAngelscriptFRotatorStaticLibrary::GetDelta(Parent, Other);
		const FRotator Relative = UAngelscriptFRotatorStaticLibrary::GetRelative(Parent, Other);
		const FRotator World = UAngelscriptFRotatorStaticLibrary::ApplyDelta(Parent, Other);
		const FRotator Local = UAngelscriptFRotatorStaticLibrary::ApplyRelative(Parent, Other);
		ASSERT_THAT(IsFalse(Delta.Equals(Relative, 0.001)));
		ASSERT_THAT(IsFalse(World.Equals(Local, 0.001)));

		const auto Verify = [&](const TCHAR* Declaration, const FRotator& Expected)
		{
			FBoundValueVmInvoker Invoker(*TestRunner, *Module, Declaration);
			Invoker.AddArgStruct(Parent).AddArgStruct(Other);
			FRotator Result = FRotator::ZeroRotator;
			return Invoker.ExecuteAndExtractStruct(Result) && TestRunner->TestTrue(Declaration, Result.Equals(Expected, 0.001));
		};
		ASSERT_THAT(IsTrue(Verify(TEXT("FRotator GetWorldDelta(FRotator, FRotator)"), Delta)));
		ASSERT_THAT(IsTrue(Verify(TEXT("FRotator ApplyWorldDelta(FRotator, FRotator)"), World)));
		ASSERT_THAT(IsTrue(Verify(TEXT("FRotator GetLocalRotation(FRotator, FRotator)"), Relative)));
		ASSERT_THAT(IsTrue(Verify(TEXT("FRotator ApplyLocalRotation(FRotator, FRotator)"), Local)));
	}
};

TEST_CASE("AngelscriptBind.Bindings.RotatorExpressionCoverage.RotatorConstruction", "[Bindings][RotatorExpressionCoverage]")
{
	FBindFixture_RuntimeRotatorExpressionCoverageTests_RotatorExpressionCoverage_0 FixtureInstance;
	FixtureInstance.RotatorConstruction();
}
TEST_CASE("AngelscriptBind.Bindings.RotatorExpressionCoverage.RotatorArithmeticOperators", "[Bindings][RotatorExpressionCoverage]")
{
	FBindFixture_RuntimeRotatorExpressionCoverageTests_RotatorExpressionCoverage_0 FixtureInstance;
	FixtureInstance.RotatorArithmeticOperators();
}
TEST_CASE("AngelscriptBind.Bindings.RotatorExpressionCoverage.RotatorUnsupportedOperators", "[Bindings][RotatorExpressionCoverage]")
{
	FBindFixture_RuntimeRotatorExpressionCoverageTests_RotatorExpressionCoverage_0 FixtureInstance;
	FixtureInstance.RotatorUnsupportedOperators();
}
TEST_CASE("AngelscriptBind.Bindings.RotatorExpressionCoverage.RotatorComparisonOperators", "[Bindings][RotatorExpressionCoverage]")
{
	FBindFixture_RuntimeRotatorExpressionCoverageTests_RotatorExpressionCoverage_0 FixtureInstance;
	FixtureInstance.RotatorComparisonOperators();
}
TEST_CASE("AngelscriptBind.Bindings.RotatorExpressionCoverage.RotatorMemberAccess", "[Bindings][RotatorExpressionCoverage]")
{
	FBindFixture_RuntimeRotatorExpressionCoverageTests_RotatorExpressionCoverage_0 FixtureInstance;
	FixtureInstance.RotatorMemberAccess();
}
TEST_CASE("AngelscriptBind.Bindings.RotatorExpressionCoverage.RotatorNormalizationMethods", "[Bindings][RotatorExpressionCoverage]")
{
	FBindFixture_RuntimeRotatorExpressionCoverageTests_RotatorExpressionCoverage_0 FixtureInstance;
	FixtureInstance.RotatorNormalizationMethods();
}
TEST_CASE("AngelscriptBind.Bindings.RotatorExpressionCoverage.RotatorConversionMethods", "[Bindings][RotatorExpressionCoverage]")
{
	FBindFixture_RuntimeRotatorExpressionCoverageTests_RotatorExpressionCoverage_0 FixtureInstance;
	FixtureInstance.RotatorConversionMethods();
}
TEST_CASE("AngelscriptBind.Bindings.RotatorExpressionCoverage.RotatorStaticMethods", "[Bindings][RotatorExpressionCoverage]")
{
	FBindFixture_RuntimeRotatorExpressionCoverageTests_RotatorExpressionCoverage_0 FixtureInstance;
	FixtureInstance.RotatorStaticMethods();
}
TEST_CASE("AngelscriptBind.Bindings.RotatorExpressionCoverage.RotatorUnsupportedStaticMethods", "[Bindings][RotatorExpressionCoverage]")
{
	FBindFixture_RuntimeRotatorExpressionCoverageTests_RotatorExpressionCoverage_0 FixtureInstance;
	FixtureInstance.RotatorUnsupportedStaticMethods();
}
TEST_CASE("AngelscriptBind.Bindings.RotatorExpressionCoverage.RotatorDeclarationsAndConfirmedMethods", "[Bindings][RotatorExpressionCoverage]")
{
	FBindFixture_RuntimeRotatorExpressionCoverageTests_RotatorExpressionCoverage_0 FixtureInstance;
	FixtureInstance.RotatorDeclarationsAndConfirmedMethods();
}
TEST_CASE("AngelscriptBind.Bindings.RotatorExpressionCoverage.DeltaAndRelativeUseDistinctCompositionOrders", "[Bindings][RotatorExpressionCoverage]")
{
	FBindFixture_RuntimeRotatorExpressionCoverageTests_RotatorExpressionCoverage_0 FixtureInstance;
	FixtureInstance.DeltaAndRelativeUseDistinctCompositionOrders();
}


#endif
