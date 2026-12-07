#include "BindTestHarness.h"
#include "RuntimeBoundValueTestInvokers.h"

#if WITH_ANGELSCRIPT_TESTS

using namespace AngelscriptBoundValueTest;

struct FBindFixture_RuntimeVectorExpressionCoverageTests_VectorExpressionCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	static asIScriptModule* CompileVectorExpression(FRuntimeLiteralFixture& Runtime, const TCHAR* Name, const FString& Source)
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
			T Result = FVector::ZeroVector;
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

	bool ExpectVectorRejection(const TCHAR* Name, const FString& Source, std::initializer_list<const TCHAR*> Reasons)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		FCompileObservation Observation;
		const bool bCompiled = Runtime.Compile(FName(Name), FString(Name) + TEXT(".as"), Source, Observation);
		TestRunner->AddInfo(FString::Printf(TEXT("OriginalVectorExpressionBoundary %s Compiled=%d"), Name, bCompiled));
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

	void ExpectVectorVmException(asIScriptModule* Module, const TCHAR* Declaration, const TCHAR* Reason)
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
		TestRunner->AddInfo(FString::Printf(TEXT("VectorExpressionException %s Status=%d Line=%d Error=%s"), Declaration, Status, Line, UTF8_TO_TCHAR(Error ? Error : "")));
		ASSERT_THAT(AreEqual(int32(asEXECUTION_EXCEPTION), Status));
		ASSERT_THAT(IsTrue(Error && FString(UTF8_TO_TCHAR(Error)).Contains(Reason, ESearchCase::CaseSensitive)));
		ASSERT_THAT(IsTrue(Line > 0));
	}

	void FVectorConstruction()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		FVector ConstructDefault()
		{
			return FVector();
		}

		FVector ConstructThreeParams()
		{
			return FVector(1, 2, 3);
		}

		FVector ConstructSingleValue()
		{
			return FVector(5);
		}

		FVector ConstructZeroVector()
		{
			return FVector::ZeroVector;
		}

		FVector ConstructOneVector()
		{
			return FVector::OneVector;
		}

		FVector ConstructForwardVector()
		{
			return FVector::ForwardVector;
		}

		FVector ConstructRightVector()
		{
			return FVector::RightVector;
		}

		FVector ConstructUpVector()
		{
			return FVector::UpVector;
		}
		)AS");
		asIScriptModule* Module = CompileVectorExpression(Runtime, TEXT("ASCovFVectorExpr_Construct"), Source);

		{
			const FString RejectedSource = TEXT(R"AS(
				void TryUnsupportedUnitFunctions()
				{
					FVector UnitX = FVector::UnitX();
					FVector UnitY = FVector::UnitY();
					FVector UnitZ = FVector::UnitZ();
				}
				)AS");
			ASSERT_THAT(IsTrue(ExpectVectorRejection(TEXT("ASCovFVectorExpr_UnitFunctionsUnsupported"), RejectedSource,
				{ TEXT("unresolved-call:FVector::UnitX"), TEXT("unresolved-call:FVector::UnitY"), TEXT("unresolved-call:FVector::UnitZ") }), TEXT("FVector UnitX/UnitY/UnitZ function aliases should remain explicit unsupported boundaries; use ForwardVector/RightVector/UpVector")));
		}

		ExpectGlobalReturn<FVector>(Module, TEXT("FVector ConstructDefault()"), FVector::ZeroVector, TEXT("FVector() default"));
		ExpectGlobalReturn<FVector>(Module, TEXT("FVector ConstructThreeParams()"), FVector(1, 2, 3), TEXT("FVector(1,2,3)"));
		ExpectGlobalReturn<FVector>(Module, TEXT("FVector ConstructSingleValue()"), FVector(5, 5, 5), TEXT("FVector(5) single value"));
		ExpectGlobalReturn<FVector>(Module, TEXT("FVector ConstructZeroVector()"), FVector::ZeroVector, TEXT("FVector::ZeroVector"));
		ExpectGlobalReturn<FVector>(Module, TEXT("FVector ConstructOneVector()"), FVector::OneVector, TEXT("FVector::OneVector"));
		ExpectGlobalReturn<FVector>(Module, TEXT("FVector ConstructForwardVector()"), FVector::ForwardVector, TEXT("FVector::ForwardVector"));
		ExpectGlobalReturn<FVector>(Module, TEXT("FVector ConstructRightVector()"), FVector::RightVector, TEXT("FVector::RightVector"));
		ExpectGlobalReturn<FVector>(Module, TEXT("FVector ConstructUpVector()"), FVector::UpVector, TEXT("FVector::UpVector"));


	}

	// -------------------------------------------------------------------------
	// FVector arithmetic operators: +, -, *, /, unary -, compound assignment.
	// -------------------------------------------------------------------------
	void FVectorArithmeticOperators()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		FVector OpAdd()
		{
			FVector a = FVector(1, 2, 3);
			FVector b = FVector(4, 5, 6);
			return a + b;
		}

		FVector OpSubtract()
		{
			FVector a = FVector(10, 20, 30);
			FVector b = FVector(1, 2, 3);
			return a - b;
		}

		FVector OpMultiplyScalar()
		{
			FVector v = FVector(2, 3, 4);
			return v * 3.0;
		}

		FVector OpDivideScalar()
		{
			FVector v = FVector(20, 40, 60);
			return v / 2.0;
		}

		FVector OpNegate()
		{
			FVector v = FVector(5, 10, 15);
			return -v;
		}

		FVector OpCompoundAdd()
		{
			FVector v = FVector(1, 2, 3);
			v += FVector(2, 3, 4);
			return v;
		}

		FVector OpCompoundSubtract()
		{
			FVector v = FVector(10, 10, 10);
			v -= FVector(3, 5, 7);
			return v;
		}

		FVector OpCompoundMultiply()
		{
			FVector v = FVector(2, 4, 6);
			v *= 2.0;
			return v;
		}

		FVector OpCompoundDivide()
		{
			FVector v = FVector(20, 40, 60);
			v /= 4.0;
			return v;
		}
		)AS");
		asIScriptModule* Module = CompileVectorExpression(Runtime, TEXT("ASCovFVectorExpr_Arithmetic"), Source);

		ExpectGlobalReturn<FVector>(Module, TEXT("FVector OpAdd()"), FVector(5, 7, 9), TEXT("vector addition"));
		ExpectGlobalReturn<FVector>(Module, TEXT("FVector OpSubtract()"), FVector(9, 18, 27), TEXT("vector subtraction"));
		ExpectGlobalReturn<FVector>(Module, TEXT("FVector OpMultiplyScalar()"), FVector(6, 9, 12), TEXT("vector * scalar"));
		ExpectGlobalReturn<FVector>(Module, TEXT("FVector OpDivideScalar()"), FVector(10, 20, 30), TEXT("vector / scalar"));
		ExpectGlobalReturn<FVector>(Module, TEXT("FVector OpNegate()"), FVector(-5, -10, -15), TEXT("vector negation"));
		ExpectGlobalReturn<FVector>(Module, TEXT("FVector OpCompoundAdd()"), FVector(3, 5, 7), TEXT("vector += "));
		ExpectGlobalReturn<FVector>(Module, TEXT("FVector OpCompoundSubtract()"), FVector(7, 5, 3), TEXT("vector -= "));
		ExpectGlobalReturn<FVector>(Module, TEXT("FVector OpCompoundMultiply()"), FVector(4, 8, 12), TEXT("vector *= "));
		ExpectGlobalReturn<FVector>(Module, TEXT("FVector OpCompoundDivide()"), FVector(5, 10, 15), TEXT("vector /= "));
	}

	// -------------------------------------------------------------------------
	// FVector comparison operators: ==, !=.
	// -------------------------------------------------------------------------
	void FVectorComparisonOperators()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		bool OpEquals_True()
		{
			FVector a = FVector(1, 2, 3);
			FVector b = FVector(1, 2, 3);
			return a == b;
		}

		bool OpEquals_False()
		{
			FVector a = FVector(1, 2, 3);
			FVector b = FVector(4, 5, 6);
			return a == b;
		}

		bool OpNotEquals_True()
		{
			FVector a = FVector(1, 2, 3);
			FVector b = FVector(4, 5, 6);
			return a != b;
		}

		bool OpNotEquals_False()
		{
			FVector a = FVector(1, 2, 3);
			FVector b = FVector(1, 2, 3);
			return a != b;
		}
		)AS");
		asIScriptModule* Module = CompileVectorExpression(Runtime, TEXT("ASCovFVectorExpr_Comparison"), Source);

		ExpectGlobalReturn<bool>(Module, TEXT("bool OpEquals_True()"), true, TEXT("vector == (equal)"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool OpEquals_False()"), false, TEXT("vector == (not equal)"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool OpNotEquals_True()"), true, TEXT("vector != (not equal)"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool OpNotEquals_False()"), false, TEXT("vector != (equal)"));
	}

	// -------------------------------------------------------------------------
	// FVector dot product and cross product.
	// -------------------------------------------------------------------------
	void FVectorDotAndCross()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		float DotProduct()
		{
			FVector a = FVector(1, 0, 0);
			FVector b = FVector(0, 1, 0);
			return a.DotProduct(b);
		}

		float DotProductGeneral()
		{
			FVector a = FVector(2, 3, 4);
			FVector b = FVector(5, 6, 7);
			return a.DotProduct(b);
		}

		FVector CrossProduct()
		{
			FVector a = FVector(1, 0, 0);
			FVector b = FVector(0, 1, 0);
			return a.CrossProduct(b);
		}
		)AS");
		asIScriptModule* Module = CompileVectorExpression(Runtime, TEXT("ASCovFVectorExpr_DotCross"), Source);

		{
			const FString RejectedSource = TEXT(R"AS(
				void TryUnsupportedVectorProducts()
				{
					FVector A = FVector(1, 0, 0);
					FVector B = FVector(0, 1, 0);
					float Dot = A | B;
					FVector Cross = A ^ B;
					float StaticDot = FVector::DotProduct(A, B);
					FVector StaticCross = FVector::CrossProduct(A, B);
				}
				)AS");
			ASSERT_THAT(IsTrue(ExpectVectorRejection(TEXT("ASCovFVectorExpr_StaticAndOperatorProductsUnsupported"), RejectedSource,
				{ TEXT("ASCovFVectorExpr_StaticAndOperatorProductsUnsupported:5:18: invalid-binary-operand-types"), TEXT("ASCovFVectorExpr_StaticAndOperatorProductsUnsupported:6:22: invalid-binary-operand-types"), TEXT("unresolved-call:FVector::DotProduct"), TEXT("unresolved-call:FVector::CrossProduct") }), TEXT("FVector product operator/static aliases should remain explicit unsupported boundaries; use member methods")));
		}

		ExpectGlobalReturn<float>(Module, TEXT("float DotProduct()"), 0.0f, TEXT("dot product operator (orthogonal)"));
		// 2*5 + 3*6 + 4*7 = 10 + 18 + 28 = 56
		ExpectGlobalReturn<float>(Module, TEXT("float DotProductGeneral()"), 56.0f, TEXT("DotProduct method"));
		ExpectGlobalReturn<FVector>(Module, TEXT("FVector CrossProduct()"), FVector(0, 0, 1), TEXT("CrossProduct method"));


	}

	// -------------------------------------------------------------------------
	// FVector methods: Length, SquaredLength, GetNormalized, IsZero, Distance, etc.
	// -------------------------------------------------------------------------
	void FVectorMethods()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		float VectorLength()
		{
			FVector v = FVector(3, 4, 0);
			return v.Size();
		}

		float VectorSquaredLength()
		{
			FVector v = FVector(3, 4, 0);
			return v.SizeSquared();
		}

		FVector VectorNormalize()
		{
			FVector v = FVector(5, 0, 0);
			return v.GetSafeNormal();
		}

		bool VectorIsZero()
		{
			FVector v = FVector::ZeroVector;
			return v.IsZero();
		}

		bool VectorIsNearlyZero()
		{
			FVector v = FVector(0.00001, 0.00001, 0.00001);
			return v.IsNearlyZero();
		}

		float VectorDistance()
		{
			FVector a = FVector(0, 0, 0);
			FVector b = FVector(3, 4, 0);
			return a.Distance(b);
		}

		float VectorDot()
		{
			FVector a = FVector(1, 2, 3);
			FVector b = FVector(4, 5, 6);
			return a.DotProduct(b);
		}

		FVector VectorCross()
		{
			FVector a = FVector(1, 0, 0);
			FVector b = FVector(0, 1, 0);
			return a.CrossProduct(b);
		}
		)AS");
		asIScriptModule* Module = CompileVectorExpression(Runtime, TEXT("ASCovFVectorExpr_Methods"), Source);

		{
			const FString RejectedSource = TEXT(R"AS(
				void TryUnsupportedVectorMethodAliases()
				{
					FVector A = FVector(3, 4, 0);
					FVector B = FVector(1, 0, 0);
					float Length = A.Length();
					float SquaredLength = A.SquaredLength();
					FVector Normal = A.GetNormalized();
					float Distance = FVector::Distance(A, B);
					float Dot = A.Dot(B);
					FVector Cross = A.Cross(B);
				}
				)AS");
			ASSERT_THAT(IsTrue(ExpectVectorRejection(TEXT("ASCovFVectorExpr_MethodAliasesUnsupported"), RejectedSource,
				{ TEXT("unresolved-member-call:Length"), TEXT("unresolved-member-call:SquaredLength"), TEXT("unresolved-member-call:GetNormalized"), TEXT("unresolved-call:FVector::Distance"), TEXT("unresolved-member-call:Dot"), TEXT("unresolved-member-call:Cross") }), TEXT("FVector legacy aliases should remain explicit unsupported boundaries; use Size/SizeSquared/GetSafeNormal/member methods")));
		}

		ExpectGlobalReturn<float>(Module, TEXT("float VectorLength()"), 5.0f, TEXT("vector Size()"));
		ExpectGlobalReturn<float>(Module, TEXT("float VectorSquaredLength()"), 25.0f, TEXT("vector SizeSquared()"));
		ExpectGlobalReturn<FVector>(Module, TEXT("FVector VectorNormalize()"), FVector(1, 0, 0), TEXT("vector GetSafeNormal()"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool VectorIsZero()"), true, TEXT("vector IsZero()"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool VectorIsNearlyZero()"), true, TEXT("vector IsNearlyZero()"));
		ExpectGlobalReturn<float>(Module, TEXT("float VectorDistance()"), 5.0f, TEXT("vector member Distance()"));
		// 1*4 + 2*5 + 3*6 = 4 + 10 + 18 = 32
		ExpectGlobalReturn<float>(Module, TEXT("float VectorDot()"), 32.0f, TEXT("vector DotProduct()"));
		ExpectGlobalReturn<FVector>(Module, TEXT("FVector VectorCross()"), FVector(0, 0, 1), TEXT("vector CrossProduct()"));


	}

	// -------------------------------------------------------------------------
	// FVector member access: X, Y, Z.
	// -------------------------------------------------------------------------
	void FVectorMemberAccess()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		float GetX()
		{
			FVector v = FVector(10, 20, 30);
			return v.X;
		}

		float GetY()
		{
			FVector v = FVector(10, 20, 30);
			return v.Y;
		}

		float GetZ()
		{
			FVector v = FVector(10, 20, 30);
			return v.Z;
		}

		FVector SetX()
		{
			FVector v = FVector(10, 20, 30);
			v.X = 100;
			return v;
		}

		FVector SetY()
		{
			FVector v = FVector(10, 20, 30);
			v.Y = 200;
			return v;
		}

		FVector SetZ()
		{
			FVector v = FVector(10, 20, 30);
			v.Z = 300;
			return v;
		}
		)AS");
		asIScriptModule* Module = CompileVectorExpression(Runtime, TEXT("ASCovFVectorExpr_MemberAccess"), Source);

		ExpectGlobalReturn<float>(Module, TEXT("float GetX()"), 10.0f, TEXT("FVector.X getter"));
		ExpectGlobalReturn<float>(Module, TEXT("float GetY()"), 20.0f, TEXT("FVector.Y getter"));
		ExpectGlobalReturn<float>(Module, TEXT("float GetZ()"), 30.0f, TEXT("FVector.Z getter"));
		ExpectGlobalReturn<FVector>(Module, TEXT("FVector SetX()"), FVector(100, 20, 30), TEXT("FVector.X setter"));
		ExpectGlobalReturn<FVector>(Module, TEXT("FVector SetY()"), FVector(10, 200, 30), TEXT("FVector.Y setter"));
		ExpectGlobalReturn<FVector>(Module, TEXT("FVector SetZ()"), FVector(10, 20, 300), TEXT("FVector.Z setter"));
	}

	void FVectorDeclarationsAndIndexAccess()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		const FVector GlobalConstVector = FVector::ZeroVector;

		float LocalDefaultIsZero()
		{
			FVector v;
			return v.X + v.Y + v.Z;
		}

		float LocalDefaultValue()
		{
			FVector v = FVector(1, 2, 3);
			return v.X + v.Y + v.Z;
		}

		float LocalConstValue()
		{
			const FVector v = FVector(1, 0, 0);
			return v.X;
		}

		float GlobalConstValue()
		{
			return GlobalConstVector.X + GlobalConstVector.Y + GlobalConstVector.Z;
		}

		float IndexRead()
		{
			FVector v = FVector(4, 5, 6);
			return v[0] + v[1] + v[2];
		}

		FVector IndexWrite()
		{
			FVector v = FVector::ZeroVector;
			v[0] = 7;
			v[1] = 8;
			v[2] = 9;
			return v;
		}

		class FPlainVectorHolder
		{
			FVector Value;

			FPlainVectorHolder()
			{
				Value = FVector(2, 4, 6);
			}
		}

		int PlainClassMemberValueRaisesBoundary()
		{
			FPlainVectorHolder Holder;
			return Holder.Value.X + Holder.Value.Y + Holder.Value.Z;
		}
		)AS");
		asIScriptModule* Module = CompileVectorExpression(Runtime, TEXT("ASCovFVectorExpr_DeclarationsIndex"), Source);

		ExpectGlobalReturn<float>(Module, TEXT("float LocalDefaultIsZero()"), 0.0f, TEXT("FVector local default declaration should be zero"));
		ExpectGlobalReturn<float>(Module, TEXT("float LocalDefaultValue()"), 6.0f, TEXT("FVector local initialized declaration"));
		ExpectGlobalReturn<float>(Module, TEXT("float LocalConstValue()"), 1.0f, TEXT("FVector local const declaration"));
		ExpectGlobalReturn<float>(Module, TEXT("float GlobalConstValue()"), 0.0f, TEXT("FVector global const declaration"));
		ExpectGlobalReturn<float>(Module, TEXT("float IndexRead()"), 15.0f, TEXT("FVector index read"));
		ExpectGlobalReturn<FVector>(Module, TEXT("FVector IndexWrite()"), FVector(7, 8, 9), TEXT("FVector index write"));
		ExpectVectorVmException(Module, TEXT("int PlainClassMemberValueRaisesBoundary()"), TEXT("Null pointer access"));
	}

	void FVectorExtendedOperatorsAndMethods()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
		FVector OpComponentMultiply()
		{
			return FVector(2, 3, 4) * FVector(5, 6, 7);
		}

		FVector OpComponentDivide()
		{
			return FVector(20, 30, 40) / FVector(2, 3, 4);
		}

		FVector OpCompoundComponentMultiply()
		{
			FVector v = FVector(2, 3, 4);
			v *= FVector(5, 6, 7);
			return v;
		}

		FVector OpCompoundComponentDivide()
		{
			FVector v = FVector(20, 30, 40);
			v /= FVector(2, 3, 4);
			return v;
		}

		bool NormalizeMutates()
		{
			FVector v = FVector(10, 0, 0);
			bool bNormalized = v.Normalize();
			return bNormalized && v.Equals(FVector(1, 0, 0), 0.001);
		}

		bool UnitAndNormalizedChecks()
		{
			FVector v = FVector(1, 0, 0);
			return v.IsUnit() && v.IsNormalized();
		}

		float DistSquaredMethod()
		{
			return FVector(1, 2, 3).DistSquared(FVector(4, 6, 3));
		}

		FVector ProjectOnToVector()
		{
			return FVector(3, 4, 0).ProjectOnTo(FVector(1, 0, 0));
		}

		FVector ProjectOnToNormalVector()
		{
			return FVector(3, 4, 0).ProjectOnToNormal(FVector(0, 1, 0));
		}

		FVector LerpVector()
		{
			return FMath::Lerp(FVector(0, 0, 0), FVector(10, 20, 30), 0.25);
		}

		FVector ClampSizeVector()
		{
			return FVector(10, 0, 0).GetClampedToSize(0, 5);
		}

		FVector ClampMaxSizeVector()
		{
			return FVector(0, 12, 0).GetClampedToMaxSize(3);
		}

		FVector RotateAroundZ()
		{
			return FVector(1, 0, 0).RotateAngleAxis(90, FVector(0, 0, 1));
		}

		bool DirectionAndLengthOutParams()
		{
			FVector Direction;
			float64 Length = 0;
			FVector(0, 3, 4).ToDirectionAndLength(Direction, Length);
			return Direction.Equals(FVector(0, 0.6, 0.8), 0.001) && Length > 4.999 && Length < 5.001;
		}
		)AS");
		asIScriptModule* Module = CompileVectorExpression(Runtime, TEXT("ASCovFVectorExpr_ExtendedMethods"), Source);

		ExpectGlobalReturn<FVector>(Module, TEXT("FVector OpComponentMultiply()"), FVector(10, 18, 28), TEXT("FVector component multiply"));
		ExpectGlobalReturn<FVector>(Module, TEXT("FVector OpComponentDivide()"), FVector(10, 10, 10), TEXT("FVector component divide"));
		ExpectGlobalReturn<FVector>(Module, TEXT("FVector OpCompoundComponentMultiply()"), FVector(10, 18, 28), TEXT("FVector component *= "));
		ExpectGlobalReturn<FVector>(Module, TEXT("FVector OpCompoundComponentDivide()"), FVector(10, 10, 10), TEXT("FVector component /= "));
		ExpectGlobalReturn<bool>(Module, TEXT("bool NormalizeMutates()"), true, TEXT("FVector.Normalize() should mutate and report success"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool UnitAndNormalizedChecks()"), true, TEXT("FVector IsUnit/IsNormalized"));
		ExpectGlobalReturn<float>(Module, TEXT("float DistSquaredMethod()"), 25.0f, TEXT("FVector.DistSquared()"));
		ExpectGlobalReturn<FVector>(Module, TEXT("FVector ProjectOnToVector()"), FVector(3, 0, 0), TEXT("FVector.ProjectOnTo()"));
		ExpectGlobalReturn<FVector>(Module, TEXT("FVector ProjectOnToNormalVector()"), FVector(0, 4, 0), TEXT("FVector.ProjectOnToNormal()"));
		ExpectGlobalReturn<FVector>(Module, TEXT("FVector LerpVector()"), FVector(2.5, 5, 7.5), TEXT("FMath::Lerp FVector"));
		ExpectGlobalReturn<FVector>(Module, TEXT("FVector ClampSizeVector()"), FVector(5, 0, 0), TEXT("FVector.GetClampedToSize()"));
		ExpectGlobalReturn<FVector>(Module, TEXT("FVector ClampMaxSizeVector()"), FVector(0, 3, 0), TEXT("FVector.GetClampedToMaxSize()"));
		ExpectVectorNearlyEqual(Module, TEXT("FVector RotateAroundZ()"), FVector(0, 1, 0), TEXT("FVector.RotateAngleAxis()"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool DirectionAndLengthOutParams()"), true, TEXT("FVector.ToDirectionAndLength() out params"));
	}

	void FVectorIndexBoundsRaiseScriptException()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(
			"void WriteOutside() { FVector Value(1, 2, 3); Value[-1] = 8.0; }\n"
			"float ReadOutside() { const FVector Value(1, 2, 3); return Value[3]; }");
		asIScriptModule* Module = CompileVectorExpression(Runtime, TEXT("VectorIndexBounds"), Source);
		ExpectVectorVmException(Module, TEXT("void WriteOutside()"), TEXT("Vector index out of bounds."));
		ExpectVectorVmException(Module, TEXT("float ReadOutside()"), TEXT("Vector index out of bounds."));
	}
};

TEST_CASE("AngelscriptBind.Bindings.VectorExpressionCoverage.FVectorConstruction", "[Bindings][VectorExpressionCoverage]")
{
	FBindFixture_RuntimeVectorExpressionCoverageTests_VectorExpressionCoverage_0 FixtureInstance;
	FixtureInstance.FVectorConstruction();
}
TEST_CASE("AngelscriptBind.Bindings.VectorExpressionCoverage.FVectorArithmeticOperators", "[Bindings][VectorExpressionCoverage]")
{
	FBindFixture_RuntimeVectorExpressionCoverageTests_VectorExpressionCoverage_0 FixtureInstance;
	FixtureInstance.FVectorArithmeticOperators();
}
TEST_CASE("AngelscriptBind.Bindings.VectorExpressionCoverage.FVectorComparisonOperators", "[Bindings][VectorExpressionCoverage]")
{
	FBindFixture_RuntimeVectorExpressionCoverageTests_VectorExpressionCoverage_0 FixtureInstance;
	FixtureInstance.FVectorComparisonOperators();
}
TEST_CASE("AngelscriptBind.Bindings.VectorExpressionCoverage.FVectorDotAndCross", "[Bindings][VectorExpressionCoverage]")
{
	FBindFixture_RuntimeVectorExpressionCoverageTests_VectorExpressionCoverage_0 FixtureInstance;
	FixtureInstance.FVectorDotAndCross();
}
TEST_CASE("AngelscriptBind.Bindings.VectorExpressionCoverage.FVectorMethods", "[Bindings][VectorExpressionCoverage]")
{
	FBindFixture_RuntimeVectorExpressionCoverageTests_VectorExpressionCoverage_0 FixtureInstance;
	FixtureInstance.FVectorMethods();
}
TEST_CASE("AngelscriptBind.Bindings.VectorExpressionCoverage.FVectorMemberAccess", "[Bindings][VectorExpressionCoverage]")
{
	FBindFixture_RuntimeVectorExpressionCoverageTests_VectorExpressionCoverage_0 FixtureInstance;
	FixtureInstance.FVectorMemberAccess();
}
TEST_CASE("AngelscriptBind.Bindings.VectorExpressionCoverage.FVectorDeclarationsAndIndexAccess", "[Bindings][VectorExpressionCoverage]")
{
	FBindFixture_RuntimeVectorExpressionCoverageTests_VectorExpressionCoverage_0 FixtureInstance;
	FixtureInstance.FVectorDeclarationsAndIndexAccess();
}
TEST_CASE("AngelscriptBind.Bindings.VectorExpressionCoverage.FVectorExtendedOperatorsAndMethods", "[Bindings][VectorExpressionCoverage]")
{
	FBindFixture_RuntimeVectorExpressionCoverageTests_VectorExpressionCoverage_0 FixtureInstance;
	FixtureInstance.FVectorExtendedOperatorsAndMethods();
}
TEST_CASE("AngelscriptBind.Bindings.VectorExpressionCoverage.FVectorIndexBoundsRaiseScriptException", "[Bindings][VectorExpressionCoverage]")
{
	FBindFixture_RuntimeVectorExpressionCoverageTests_VectorExpressionCoverage_0 FixtureInstance;
	FixtureInstance.FVectorIndexBoundsRaiseScriptException();
}


#endif
