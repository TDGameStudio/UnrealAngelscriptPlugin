#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "Math/Box.h"
#include "Math/Plane.h"
#include "Math/Vector4.h"
#include "Math/IntPoint.h"
#include "Math/IntVector.h"
#include "Templates/Function.h"
#include <type_traits>

#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeGeometricValueCoverageTests_GeometricValueCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    class FScopedAngelscriptModule
    {
        FRuntimeLiteralFixture Runtime;
        asIScriptModule* Module = nullptr;
    public:
        FScopedAngelscriptModule(FAutomationTestBase& Test, const TCHAR* Name, const FString& Source) : Runtime(Test)
        {
            FCompileObservation Observation;
            const bool Ready = Runtime.Compile(FName(Name), FString(Name)+TEXT(".as"), Source, Observation);
            if (!Test.TestTrue(TEXT("Original geometric value module should compile"), Ready)) return;
            Module = Runtime.CompiledOwner->GetScriptEngine()->GetModule(TCHAR_TO_UTF8(Name));
            Test.TestNotNull(TEXT("Find the published original input module"), Module);
        }
        asIScriptModule* Get() const { return Module; }
        bool IsValid() const { return Module != nullptr; }
        asIScriptModule& GetModule() const { check(Module); return *Module; }
    };

    static bool ExecuteAndExpectInt(FAutomationTestBase& Test, asIScriptModule& Module,
        const TCHAR* Declaration, const TCHAR* Label, int32 Expected)
    {
        Test.AddInfo(Label);
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test, Module, Declaration);
        return Invoke.IsValid() && Test.TestEqual(Label, Invoke.CallAndReturn<int32>(INDEX_NONE), Expected);
    }
    static bool CompileAndExpectFailure(FAutomationTestBase& Test,
        const TCHAR* ModuleName, const FString& Source, const TCHAR* Label,
        TArrayView<const FString> ExpectedDiagnosticFragments)
    {
        FRuntimeLiteralFixture Runtime(Test);
        Test.AddInfo(Label);
        FCompileObservation Observation;
        const bool bCompiled = Runtime.Compile(FName(ModuleName), FString(ModuleName) + TEXT(".as"), Source, Observation);
        bool bPassed = Test.TestFalse(*FString::Printf(TEXT("%s should fail to compile as an explicit binding boundary"), Label), bCompiled);
        bPassed &= Test.TestEqual(*FString::Printf(TEXT("%s compile result should be Error"), Label), Observation.CompileResult, ECompileResult::Error);
        bPassed &= Test.TestEqual(TEXT("Rejected source must publish no compiled module"), Observation.CompiledModuleCount, 0);
        bPassed &= Test.TestTrue(TEXT("The actual source must reach the new preprocessor"), Observation.bUsedPreprocessor);
        for (const FString& ExpectedFragment : ExpectedDiagnosticFragments)
        {
            const bool bFound = Observation.Diagnostics.ContainsByPredicate([&](const FCompileDiagnosticObservation& Diagnostic)
            {
                return Diagnostic.bIsError && Diagnostic.Message.Contains(ExpectedFragment);
            });
            bPassed &= Test.TestTrue(*FString::Printf(TEXT("%s diagnostics should contain '%s'"), Label, *ExpectedFragment), bFound);
        }
        if (Runtime.CompiledOwner)
        {
            bPassed &= Test.TestFalse(TEXT("Rejected source must leave the new Runtime unready"), Runtime.CompiledOwner->IsReady());
            bPassed &= Test.TestEqual(TEXT("Rejected source releases its owned SDK"),
                Runtime.CompiledOwner->GetNativeEngineReleaseCount(), Runtime.CompiledOwner->GetNativeEngineCreateCount());
        }
        Runtime.StopCompiled();
        return bPassed;
    }

	// Helper
	template <typename T>
	void ExpectGlobalReturn(asIScriptModule* Module, const TCHAR* Declaration, const T& Expected, const TCHAR* Message)
	{
		ASSERT_THAT(IsNotNull(Module, TEXT("math geometric module should compile before executing global function")));
		if (Module == nullptr)
		{
			return;
		}

		AngelscriptBoundValueTest::FBoundValueVmInvoker Invoker(*TestRunner, *Module, Declaration);
		ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("math geometric global function should resolve and prepare")));
		if (!Invoker.IsValid())
		{
			return;
		}
		T Result{};
		if constexpr (std::is_same_v<T, float>)
		{
			// AS `float` is double-backed on this fork (asEP_FLOAT_IS_FLOAT64=1):
			// read the return register as double before narrowing to float.
			Result = static_cast<float>(Invoker.CallAndReturn<double>(0.0));
		}
		else if constexpr (std::is_same_v<T, bool>
			|| std::is_same_v<T, int32>
			|| std::is_same_v<T, uint32>
			|| std::is_same_v<T, double>)
		{
			Result = Invoker.CallAndReturn<T>(T{});
		}
		else
		{
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
		}
		if constexpr (std::is_floating_point_v<T>)
		{
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Expected, Result, static_cast<T>(0.001)), Message));
		}
		else
		{
			ASSERT_THAT(AreEqual(Expected, Result, Message));
		}
	}

	template <typename T>
	void ExpectGlobalStructSatisfies(asIScriptModule* Module, const TCHAR* Declaration, TFunctionRef<bool(const T&)> Predicate, const TCHAR* Message)
	{
		ASSERT_THAT(IsNotNull(Module, TEXT("math geometric module should compile before extracting struct")));
		if (Module == nullptr)
		{
			return;
		}

		AngelscriptBoundValueTest::FBoundValueVmInvoker Invoker(*TestRunner, *Module, Declaration);
		ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("math geometric struct function should resolve and prepare")));
		if (!Invoker.IsValid())
		{
			return;
		}

		T Result{};
		ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
		ASSERT_THAT(IsTrue(Predicate(Result), Message));
	}

	// -------------------------------------------------------------------------
	// FTransform construction patterns
	// -------------------------------------------------------------------------
	void FTransformConstruction()
	{

		FScopedAngelscriptModule ScopedModule(*TestRunner, TEXT("ASCovMathGeom_FTransformConstruct"), TEXT(R"AS(
		FTransform TestDefaultConstruction()
		{
			return FTransform();
		}

		FTransform TestIdentity()
		{
			return FTransform::Identity;
		}

		FTransform TestLocationOnly()
		{
			return FTransform(FVector(100, 200, 300));
		}

		FTransform TestFullConstruction()
		{
			FQuat rot = FQuat(FRotator(0, 90, 0));
			FVector loc = FVector(100, 200, 300);
			FVector scale = FVector(2, 2, 2);
			return FTransform(rot, loc, scale);
		}

		FVector TestGetLocation()
		{
			FTransform t = FTransform(FVector(100, 200, 300));
			return t.GetLocation();
		}

		FQuat TestGetRotation()
		{
			FQuat rot = FQuat(FRotator(0, 90, 0));
			FTransform t = FTransform(rot, FVector::ZeroVector, FVector(1,1,1));
			return t.GetRotation();
		}

		FVector TestGetScale()
		{
			FTransform t = FTransform(FQuat::Identity, FVector::ZeroVector, FVector(2, 3, 4));
			return t.GetScale3D();
		}

		FTransform TestSetLocation()
		{
			FTransform t = FTransform::Identity;
			t.SetLocation(FVector(50, 100, 150));
			return t;
		}

		FTransform TestSetScale()
		{
			FTransform t = FTransform::Identity;
			t.SetScale3D(FVector(3, 3, 3));
			return t;
		}
		)AS"));
		asIScriptModule* Module = ScopedModule.Get();

		ExpectGlobalStructSatisfies<FTransform>(Module,
			TEXT("FTransform TestDefaultConstruction()"),
			[](const FTransform& Result) { return Result.Equals(FTransform::Identity, 0.001); },
			TEXT("FTransform default construction"));
		ExpectGlobalStructSatisfies<FTransform>(Module,
			TEXT("FTransform TestIdentity()"),
			[](const FTransform& Result) { return Result.Equals(FTransform::Identity, 0.001); },
			TEXT("FTransform::Identity"));
		ExpectGlobalStructSatisfies<FTransform>(Module,
			TEXT("FTransform TestLocationOnly()"),
			[](const FTransform& Result) { return Result.GetLocation().Equals(FVector(100, 200, 300), 0.001); },
			TEXT("FTransform location-only construction"));
		ExpectGlobalStructSatisfies<FTransform>(Module,
			TEXT("FTransform TestFullConstruction()"),
			[](const FTransform& Result) { return Result.GetLocation().Equals(FVector(100, 200, 300), 0.001) && Result.GetScale3D().Equals(FVector(2, 2, 2), 0.001); },
			TEXT("FTransform full construction"));
		ExpectGlobalStructSatisfies<FVector>(Module,
			TEXT("FVector TestGetLocation()"),
			[](const FVector& Result) { return Result.Equals(FVector(100, 200, 300), 0.001); },
			TEXT("FTransform.Location accessor"));
		ExpectGlobalStructSatisfies<FQuat>(Module,
			TEXT("FQuat TestGetRotation()"),
			[](const FQuat& Result) { return !Result.Equals(FQuat::Identity, 0.001); },
			TEXT("FTransform.Rotation accessor"));
		ExpectGlobalStructSatisfies<FVector>(Module,
			TEXT("FVector TestGetScale()"),
			[](const FVector& Result) { return Result.Equals(FVector(2, 3, 4), 0.001); },
			TEXT("FTransform.Scale3D accessor"));
		ExpectGlobalStructSatisfies<FTransform>(Module,
			TEXT("FTransform TestSetLocation()"),
			[](const FTransform& Result) { return Result.GetLocation().Equals(FVector(50, 100, 150), 0.001); },
			TEXT("FTransform.Location setter"));
		ExpectGlobalStructSatisfies<FTransform>(Module,
			TEXT("FTransform TestSetScale()"),
			[](const FTransform& Result) { return Result.GetScale3D().Equals(FVector(3, 3, 3), 0.001); },
			TEXT("FTransform.Scale3D setter"));
	}

	void FTransformOperations()
	{

		FScopedAngelscriptModule ScopedModule(*TestRunner, TEXT("ASCovMathGeom_FTransformOperations"), TEXT(R"AS(
		FVector TestMultiplyTransformLocation()
		{
			FTransform First = FTransform(FVector(10, 0, 0));
			FTransform Second = FTransform(FVector(0, 20, 0));
			FTransform Combined = First * Second;
			return Combined.GetLocation();
		}

		FVector TestTransformPosition()
		{
			FTransform Transform = FTransform(FQuat::Identity, FVector(10, 20, 30), FVector(2, 2, 2));
			return Transform.TransformPosition(FVector(1, 2, 3));
		}

		FVector TestTransformVector()
		{
			FTransform Transform = FTransform(FQuat::Identity, FVector(10, 20, 30), FVector(2, 3, 4));
			return Transform.TransformVector(FVector(1, 2, 3));
		}

		FVector TestInverseTransformPosition()
		{
			FTransform Transform = FTransform(FQuat::Identity, FVector(10, 20, 30), FVector(2, 2, 2));
			return Transform.InverseTransformPosition(FVector(12, 24, 36));
		}

		FVector TestInverseTransformRoundTrip()
		{
			FTransform Transform = FTransform(FQuat::Identity, FVector(10, 20, 30), FVector(2, 3, 4));
			FVector Local = FVector(3, 4, 5);
			return Transform.Inverse().TransformPosition(Transform.TransformPosition(Local));
		}

		FVector TestTransformPositionNoScale()
		{
			FTransform Transform = FTransform(FQuat::Identity, FVector(10, 20, 30), FVector(2, 3, 4));
			return Transform.TransformPositionNoScale(FVector(1, 2, 3));
		}

		FVector TestInverseTransformVector()
		{
			FTransform Transform = FTransform(FQuat::Identity, FVector::ZeroVector, FVector(2, 4, 5));
			return Transform.InverseTransformVector(FVector(4, 8, 10));
		}

		FVector TestInverseTransformVectorNoScale()
		{
			FTransform Transform = FTransform(FQuat::Identity, FVector::ZeroVector, FVector(2, 4, 5));
			return Transform.InverseTransformVectorNoScale(FVector(4, 8, 10));
		}

		FVector TestScaleTranslationAndAdd()
		{
			FTransform Transform = FTransform(FVector(10, 20, 30));
			Transform.ScaleTranslation(2.0);
			Transform.AddToTranslation(FVector(1, 2, 3));
			return Transform.GetTranslation();
		}

		FVector TestBlendLocation()
		{
			FTransform A = FTransform(FVector(0, 0, 0));
			FTransform B = FTransform(FVector(10, 20, 30));
			FTransform Result;
			Result.Blend(A, B, 0.5f);
			return Result.GetTranslation();
		}

		bool TestEqualsNoScale()
		{
			FTransform A = FTransform(FQuat::Identity, FVector(1, 2, 3), FVector(1, 1, 1));
			FTransform B = FTransform(FQuat::Identity, FVector(1, 2, 3), FVector(4, 5, 6));
			return A.EqualsNoScale(B, 0.001);
		}

		bool TestTranslationEqualsAndSubtract()
		{
			FTransform A = FTransform(FQuat::Identity, FVector(10, 20, 30), FVector(1, 1, 1));
			FTransform B = FTransform(FQuat::Identity, FVector(3, 5, 7), FVector(9, 9, 9));
			FVector Difference = A.SubtractTranslations(B);
			return A.TranslationEquals(FTransform(FVector(10, 20, 30)), 0.001)
				&& Difference.Equals(FVector(7, 15, 23), 0.001);
		}

		bool TestSetTranslationScaleAndDeterminant()
		{
			FTransform Transform = FTransform::Identity;
			Transform.SetTranslationAndScale3D(FVector(1, 2, 3), FVector(2, 3, 4));
			return Transform.GetTranslation().Equals(FVector(1, 2, 3), 0.001)
				&& Transform.GetScale3D().Equals(FVector(2, 3, 4), 0.001)
				&& FMath::IsNearlyEqual(Transform.GetDeterminant(), 24.0, 0.001);
		}

		bool TestRotatorConversion()
		{
			FTransform Transform = FTransform(FRotator(10, 20, 30));
			FRotator Rotator = Transform.Rotator();
			return FMath::IsNearlyEqual(Rotator.Pitch, 10.0, 0.001)
				&& FMath::IsNearlyEqual(Rotator.Yaw, 20.0, 0.001)
				&& FMath::IsNearlyEqual(Rotator.Roll, 30.0, 0.001);
		}

		bool TestValidityHelpers()
		{
			FTransform Transform = FTransform(FQuat::Identity, FVector(1, 2, 3), FVector(2, 2, 2));
			return Transform.IsValid() && !Transform.ContainsNaN();
		}

		float TestAxisScale()
		{
			FTransform Transform = FTransform(FQuat::Identity, FVector::ZeroVector, FVector(2, 5, 3));
			return Transform.GetMaximumAxisScale() + Transform.GetMinimumAxisScale();
		}
		)AS"));
		asIScriptModule* Module = ScopedModule.Get();
		ASSERT_THAT(IsNotNull(Module, TEXT("FTransform operations module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		auto ExpectVectorReturn = [this, Module](const TCHAR* Declaration, const FVector& Expected, const TCHAR* Message)
		{
			ExpectGlobalStructSatisfies<FVector>(Module,
				Declaration,
				[Expected](const FVector& Result) { return Result.Equals(Expected, 0.001); },
				Message);
		};

		ExpectVectorReturn(TEXT("FVector TestMultiplyTransformLocation()"), FVector(10, 20, 0), TEXT("FTransform multiplication should combine translations"));
		ExpectVectorReturn(TEXT("FVector TestTransformPosition()"), FVector(12, 24, 36), TEXT("FTransform.TransformPosition() should apply scale and translation"));
		ExpectVectorReturn(TEXT("FVector TestTransformVector()"), FVector(2, 6, 12), TEXT("FTransform.TransformVector() should apply scale without translation"));
		ExpectVectorReturn(TEXT("FVector TestInverseTransformPosition()"), FVector(1, 2, 3), TEXT("FTransform.InverseTransformPosition() should reverse TransformPosition"));
		ExpectVectorReturn(TEXT("FVector TestInverseTransformRoundTrip()"), FVector(3, 4, 5), TEXT("FTransform.Inverse() should reverse TransformPosition"));
		ExpectVectorReturn(TEXT("FVector TestTransformPositionNoScale()"), FVector(11, 22, 33), TEXT("FTransform.TransformPositionNoScale() should ignore scale"));
		ExpectVectorReturn(TEXT("FVector TestInverseTransformVector()"), FVector(2, 2, 2), TEXT("FTransform.InverseTransformVector() should reverse vector scale"));
		ExpectVectorReturn(TEXT("FVector TestInverseTransformVectorNoScale()"), FVector(4, 8, 10), TEXT("FTransform.InverseTransformVectorNoScale() should ignore scale"));
		ExpectVectorReturn(TEXT("FVector TestScaleTranslationAndAdd()"), FVector(21, 42, 63), TEXT("ScaleTranslation and AddToTranslation should mutate translation"));
		ExpectVectorReturn(TEXT("FVector TestBlendLocation()"), FVector(5, 10, 15), TEXT("FTransform.Blend() should interpolate translation"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool TestEqualsNoScale()"), true, TEXT("FTransform.EqualsNoScale() should ignore scale"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool TestTranslationEqualsAndSubtract()"), true, TEXT("FTransform translation comparison and subtraction helpers"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool TestSetTranslationScaleAndDeterminant()"), true, TEXT("FTransform SetTranslationAndScale3D/GetDeterminant helpers"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool TestRotatorConversion()"), true, TEXT("FTransform.Rotator() should expose rotation conversion"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool TestValidityHelpers()"), true, TEXT("FTransform validity helpers"));
		ExpectGlobalReturn<float>(Module, TEXT("float TestAxisScale()"), 7.0f, TEXT("FTransform axis scale helpers"));
	}

	void Vector4IntPointIntVectorExpressions()
	{

		FScopedAngelscriptModule ScopedModule(*TestRunner, TEXT("ASCovMathGeom_Vector4IntStructExpressions"), TEXT(R"AS(
		FVector4 TestVector4Construction()
		{
			return FVector4(1, 2, 3, 4);
		}

		FVector4 TestVector4FromVector()
		{
			return FVector4(FVector(5, 6, 7), 8);
		}

		float64 TestVector4MembersAndIndex()
		{
			FVector4 Value = FVector4(1, 2, 3, 4);
			return Value.X + Value.Y + Value.Z + Value.W + Value[2];
		}

		FVector4 TestVector4Arithmetic()
		{
			FVector4 Value = FVector4(1, 2, 3, 4);
			Value = (Value + FVector4(1, 1, 1, 1)) * 2.0;
			return Value / 2.0;
		}

		FIntPoint TestIntPointConstruction()
		{
			return FIntPoint(3, 4);
		}

		int TestIntPointMembersIndexAndMethods()
		{
			FIntPoint Point = FIntPoint(3, 7);
			return Point.X + Point.Y + Point[0] + Point.GetMax() + Point.GetMin() + Point.Size();
		}

		FIntPoint TestIntPointArithmetic()
		{
			FIntPoint Point = FIntPoint(2, 4);
			Point += FIntPoint(3, 5);
			Point *= 2;
			Point /= 2;
			return Point - FIntPoint(1, 1);
		}

		FIntVector TestIntVectorConstruction()
		{
			return FIntVector(1, 2, 3);
		}

		int TestIntVectorMembersIndexAndMethods()
		{
			FIntVector Value = FIntVector(2, 5, 8);
			return Value.X + Value.Y + Value.Z + Value[2] + Value.GetMax() + Value.GetMin() + Value.Size();
		}

		FIntVector TestIntVectorArithmetic()
		{
			FIntVector Value = FIntVector(2, 4, 6);
			Value += FIntVector(3, 5, 7);
			Value -= FIntVector(1, 1, 1);
			Value *= 2;
			Value /= 2;
			return -Value;
		}

		bool TestIntVectorIsZero()
		{
			return FIntVector().IsZero() && !FIntVector(1, 0, 0).IsZero();
		}
		)AS"));
		asIScriptModule* Module = ScopedModule.Get();

		ExpectGlobalStructSatisfies<FVector4>(Module,
			TEXT("FVector4 TestVector4Construction()"),
			[](const FVector4& Result) { return Result == FVector4(1, 2, 3, 4); },
			TEXT("FVector4 construction should expose XYZ/W"));
		ExpectGlobalStructSatisfies<FVector4>(Module,
			TEXT("FVector4 TestVector4FromVector()"),
			[](const FVector4& Result) { return Result == FVector4(5, 6, 7, 8); },
			TEXT("FVector4 FVector+W construction"));
		ExpectGlobalReturn<double>(Module, TEXT("float64 TestVector4MembersAndIndex()"), 13.0, TEXT("FVector4 members and index access"));
		ExpectGlobalStructSatisfies<FVector4>(Module,
			TEXT("FVector4 TestVector4Arithmetic()"),
			[](const FVector4& Result) { return Result == FVector4(2, 3, 4, 5); },
			TEXT("FVector4 arithmetic"));
		ExpectGlobalReturn<FIntPoint>(Module, TEXT("FIntPoint TestIntPointConstruction()"), FIntPoint(3, 4), TEXT("FIntPoint construction"));
		ExpectGlobalReturn<int32>(Module, TEXT("int TestIntPointMembersIndexAndMethods()"), 30, TEXT("FIntPoint members/index/methods"));
		ExpectGlobalReturn<FIntPoint>(Module, TEXT("FIntPoint TestIntPointArithmetic()"), FIntPoint(4, 8), TEXT("FIntPoint arithmetic"));
		ExpectGlobalReturn<FIntVector>(Module, TEXT("FIntVector TestIntVectorConstruction()"), FIntVector(1, 2, 3), TEXT("FIntVector construction"));
		ExpectGlobalReturn<int32>(Module, TEXT("int TestIntVectorMembersIndexAndMethods()"), 42, TEXT("FIntVector members/index/methods"));
		ExpectGlobalReturn<FIntVector>(Module, TEXT("FIntVector TestIntVectorArithmetic()"), FIntVector(-4, -8, -12), TEXT("FIntVector arithmetic"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool TestIntVectorIsZero()"), true, TEXT("FIntVector IsZero"));
	}

	void FMatrixReturnApiCompiles()
	{
		// FMatrix is now a registered return type, so FTransform matrix-return APIs
		// (historically a compile-failure boundary) compile successfully.

		FScopedAngelscriptModule ScopedModule(*TestRunner, TEXT("ASCovMathGeom_FMatrixReturn"), TEXT(R"AS(
		FMatrix TriggerMatrixReturn()
		{
			return FTransform::Identity.ToMatrixWithScale();
		}
		)AS"));
		asIScriptModule* Module = ScopedModule.Get();
		ASSERT_THAT(IsNotNull(Module, TEXT("FTransform.ToMatrixWithScale() should compile now that FMatrix is a registered return type")));
	}

	void FBoxOperations()
	{

		FScopedAngelscriptModule ScopedModule(*TestRunner, TEXT("ASCovMathGeom_FBox"), TEXT(R"AS(
		FBox TestConstruction()
		{
			FVector min = FVector(0, 0, 0);
			FVector max = FVector(100, 100, 100);
			return FBox(min, max);
		}

		FBox TestBuildAABB()
		{
			return FBox::BuildAABB(FVector(50, 50, 50), FVector(50, 50, 50));
		}

		bool TestIsInside()
		{
			FBox box = FBox(FVector(0, 0, 0), FVector(100, 100, 100));
			FVector point = FVector(50, 50, 50);
			return box.IsInside(point);
		}

		bool TestIsInsideOutside()
		{
			FBox box = FBox(FVector(0, 0, 0), FVector(100, 100, 100));
			FVector point = FVector(200, 200, 200);
			return box.IsInside(point);
		}

		FVector TestGetCenter()
		{
			FBox box = FBox(FVector(0, 0, 0), FVector(100, 100, 100));
			return box.GetCenter();
		}

		FVector TestGetExtent()
		{
			FBox box = FBox(FVector(0, 0, 0), FVector(100, 100, 100));
			return box.GetExtent();
		}

		FVector TestGetSize()
		{
			FBox box = FBox(FVector(0, 0, 0), FVector(100, 100, 100));
			return box.Max - box.Min;
		}

		float TestGetVolume()
		{
			FBox box = FBox(FVector(0, 0, 0), FVector(10, 10, 10));
			return box.GetVolume();
		}

		FBox TestExpandBy()
		{
			FBox box = FBox(FVector(0, 0, 0), FVector(100, 100, 100));
			return box.ExpandBy(10.0);
		}

		FBox TestPlusOperator()
		{
			FBox box = FBox(FVector(0, 0, 0), FVector(100, 100, 100));
			FVector point = FVector(200, 200, 200);
			return box + point;
		}

		bool TestIsValid()
		{
			// FBox::IsValid (uint8 member) is not exposed on the AS binding surface;
			// verify validity through the supported volume/extent surface instead.
			FBox box = FBox(FVector(0, 0, 0), FVector(100, 100, 100));
			return box.GetVolume() > 0.0 && box.Max.Equals(FVector(100, 100, 100), 0.001);
		}

		bool TestIntersectAndOverlap()
		{
			FBox box = FBox(FVector(0, 0, 0), FVector(10, 10, 10));
			FBox other = FBox(FVector(5, 5, 5), FVector(20, 20, 20));
			FBox overlap = box.Overlap(other);
			return box.Intersect(other)
				&& box.IntersectXY(other)
				&& overlap.Min.Equals(FVector(5, 5, 5), 0.001)
				&& overlap.Max.Equals(FVector(10, 10, 10), 0.001);
		}

		bool TestInsideBoxAndBoundaryVariants()
		{
			FBox box = FBox(FVector(0, 0, 0), FVector(10, 10, 10));
			FBox inner = FBox(FVector(2, 2, 2), FVector(8, 8, 8));
			FVector boundary = FVector(10, 5, 5);
			FVector outsideZ = FVector(5, 5, 20);
			return box.IsInside(inner)
				&& !box.IsInside(boundary)
				&& box.IsInsideOrOn(boundary)
				&& box.IsInsideXY(outsideZ)
				&& box.IsInsideOrOnXY(FVector(10, 5, 20));
		}

		bool TestGetCenterAndExtentsOutParams()
		{
			FBox box = FBox(FVector(-2, -4, -6), FVector(6, 8, 10));
			FVector center;
			FVector extents;
			box.GetCenterAndExtents(center, extents);
			return center.Equals(FVector(2, 2, 2), 0.001)
				&& extents.Equals(FVector(4, 6, 8), 0.001);
		}

		bool TestClosestShiftMoveAndVectorExpand()
		{
			FBox box = FBox(FVector(0, 0, 0), FVector(10, 10, 10));
			FBox expanded = box.ExpandBy(FVector(1, 2, 3));
			FBox shifted = box.ShiftBy(FVector(5, 0, 0));
			FBox moved = box.MoveTo(FVector(100, 100, 100));
			FVector closest = box.GetClosestPointTo(FVector(20, 5, -5));
			return expanded.Min.Equals(FVector(-1, -2, -3), 0.001)
				&& expanded.Max.Equals(FVector(11, 12, 13), 0.001)
				&& shifted.Min.Equals(FVector(5, 0, 0), 0.001)
				&& shifted.Max.Equals(FVector(15, 10, 10), 0.001)
				&& moved.GetCenter().Equals(FVector(100, 100, 100), 0.001)
				&& closest.Equals(FVector(10, 5, 0), 0.001);
		}
		)AS"));
		asIScriptModule* Module = ScopedModule.Get();

		ExpectGlobalStructSatisfies<FBox>(Module,
			TEXT("FBox TestConstruction()"),
			[](const FBox& Result) { return Result.Min.Equals(FVector(0, 0, 0), 0.001) && Result.Max.Equals(FVector(100, 100, 100), 0.001); },
			TEXT("FBox construction"));
		ExpectGlobalStructSatisfies<FBox>(Module,
			TEXT("FBox TestBuildAABB()"),
			[](const FBox& Result) { return Result.Min.Equals(FVector(0, 0, 0), 0.001) && Result.Max.Equals(FVector(100, 100, 100), 0.001); },
			TEXT("FBox BuildAABB"));

		ExpectGlobalReturn<bool>(Module, TEXT("bool TestIsInside()"), true, TEXT("FBox.IsInside() point inside"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool TestIsInsideOutside()"), false, TEXT("FBox.IsInside() point outside"));

		ExpectGlobalStructSatisfies<FVector>(Module,
			TEXT("FVector TestGetCenter()"),
			[](const FVector& Result) { return Result.Equals(FVector(50, 50, 50), 0.001); },
			TEXT("FBox.GetCenter()"));
		ExpectGlobalStructSatisfies<FVector>(Module,
			TEXT("FVector TestGetExtent()"),
			[](const FVector& Result) { return Result.Equals(FVector(50, 50, 50), 0.001); },
			TEXT("FBox.GetExtent()"));
		ExpectGlobalStructSatisfies<FVector>(Module,
			TEXT("FVector TestGetSize()"),
			[](const FVector& Result) { return Result.Equals(FVector(100, 100, 100), 0.001); },
			TEXT("FBox.GetSize()"));

		ExpectGlobalReturn<float>(Module, TEXT("float TestGetVolume()"), 1000.0f, TEXT("FBox.GetVolume()"));

		ExpectGlobalStructSatisfies<FBox>(Module,
			TEXT("FBox TestExpandBy()"),
			[](const FBox& Result) { return (Result.Max - Result.Min).Equals(FVector(120, 120, 120), 0.001); },
			TEXT("FBox.ExpandBy()"));
		ExpectGlobalStructSatisfies<FBox>(Module,
			TEXT("FBox TestPlusOperator()"),
			[](const FBox& Result) { return Result.Max.Equals(FVector(200, 200, 200), 0.001); },
			TEXT("FBox + FVector operator"));

		ExpectGlobalReturn<bool>(Module, TEXT("bool TestIsValid()"), true, TEXT("FBox validity via supported volume/extent surface (IsValid member not bound)"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool TestIntersectAndOverlap()"), true, TEXT("FBox Intersect/IntersectXY/Overlap"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool TestInsideBoxAndBoundaryVariants()"), true, TEXT("FBox IsInside variants should distinguish boundary and XY checks"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool TestGetCenterAndExtentsOutParams()"), true, TEXT("FBox.GetCenterAndExtents() out params"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool TestClosestShiftMoveAndVectorExpand()"), true, TEXT("FBox closest/shift/move/vector ExpandBy helpers"));
	}

	void FBox2DUnsupportedBoundary()
	{
		FScopedAngelscriptModule ScopedModule(*TestRunner, TEXT("ASCovMathGeom_FBox2D"), TEXT(R"AS(
		bool TestFBox2DIsInside()
		{
			FBox2D Box = FBox2D(FVector2D(0, 0), FVector2D(100, 100));
			return Box.IsInside(FVector2D(50, 50)) && !Box.IsInside(FVector2D(150, 50));
		}
		)AS"));
		ASSERT_THAT(IsTrue(ScopedModule.IsValid(), TEXT("FBox2D runtime bind should compile")));
		if (!ScopedModule.IsValid()) return;
		ExpectGlobalReturn<bool>(ScopedModule.Get(), TEXT("bool TestFBox2DIsInside()"), true, TEXT("FBox2D.IsInside() should work via runtime bind"));
	}

	void FPlaneOperations()
	{

		FScopedAngelscriptModule ScopedModule(*TestRunner, TEXT("ASCovMathGeom_FPlane"), TEXT(R"AS(
		FPlane TestConstruction()
		{
			FVector normal = FVector(0, 0, 1);
			FVector location = FVector(0, 0, 10);
			return FPlane(location, normal);
		}

		FPlane TestConstructionFromPoints()
		{
			FVector a = FVector(0, 0, 0);
			FVector b = FVector(1, 0, 0);
			FVector c = FVector(0, 1, 0);
			return FPlane(a, b, c);
		}

		FPlane TestConstructionFromVector()
		{
			return FPlane(FVector::ZeroVector, FVector(0, 0, 1));
		}

		float TestPlaneDot()
		{
			FPlane plane = FPlane(FVector::ZeroVector, FVector(0, 0, 1));
			FVector point = FVector(0, 0, 10);
			return plane.PlaneDot(point);
		}

		FVector TestGetNormal()
		{
			FPlane plane = FPlane(FVector(0, 0, 10), FVector(0, 0, 2));
			return plane.GetNormal();
		}

		FVector TestGetOrigin()
		{
			FPlane plane = FPlane(FVector(0, 0, 10), FVector(0, 0, 1));
			return plane.GetOrigin();
		}

		bool TestEquals()
		{
			// FPlane has no AS-facing opEquals/Equals; compare via the supported
			// normal + plane-distance surface instead.
			FPlane a = FPlane(FVector(0, 0, 10), FVector(0, 0, 1));
			FPlane b = FPlane(FVector(0, 0, 10), FVector(0, 0, 1));
			return a.GetNormal().Equals(b.GetNormal(), 0.001)
				&& FMath::Abs(a.PlaneDot(FVector::ZeroVector) - b.PlaneDot(FVector::ZeroVector)) < 0.001;
		}

		bool TestRayPlaneIntersection()
		{
			FPlane plane = FPlane(FVector::ZeroVector, FVector(0, 0, 1));
			FVector intersection = plane.RayPlaneIntersection(FVector(0, 0, -5), FVector(0, 0, 1));
			return intersection.Equals(FVector::ZeroVector, 0.001);
		}

		bool TestSegmentPlaneIntersection()
		{
			FPlane plane = FPlane(FVector::ZeroVector, FVector(0, 0, 1));
			FVector intersection;
			bool hit = plane.SegmentPlaneIntersection(FVector(0, 0, -5), FVector(0, 0, 5), intersection);
			return hit && intersection.Equals(FVector::ZeroVector, 0.001);
		}
		)AS"));
		asIScriptModule* Module = ScopedModule.Get();

		ExpectGlobalStructSatisfies<FPlane>(Module,
			TEXT("FPlane TestConstruction()"),
			[](const FPlane& Result) { return Result.Z > 0.9f && FMath::Abs(Result.W - 10.0f) < 0.1f; },
			TEXT("FPlane construction"));
		ExpectGlobalStructSatisfies<FPlane>(Module,
			TEXT("FPlane TestConstructionFromPoints()"),
			[](const FPlane& Result) { return Result.Z > 0.9f || Result.Z < -0.9f; },
			TEXT("FPlane construction from points"));
		ExpectGlobalStructSatisfies<FPlane>(Module,
			TEXT("FPlane TestConstructionFromVector()"),
			[](const FPlane& Result) { return Result.Z > 0.9f; },
			TEXT("FPlane construction from vector"));
		ExpectGlobalReturn<float>(Module, TEXT("float TestPlaneDot()"), 10.0f, TEXT("FPlane.PlaneDot()"));
		ExpectGlobalStructSatisfies<FVector>(Module,
			TEXT("FVector TestGetNormal()"),
			[](const FVector& Result) { return Result.Equals(FVector(0, 0, 1), 0.001); },
			TEXT("FPlane.GetNormal()"));
		ExpectGlobalStructSatisfies<FVector>(Module,
			TEXT("FVector TestGetOrigin()"),
			[](const FVector& Result) { return Result.Equals(FVector(0, 0, 10), 0.001); },
			TEXT("FPlane.GetOrigin()"));

		ExpectGlobalReturn<bool>(Module, TEXT("bool TestEquals()"), true, TEXT("FPlane equality"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool TestRayPlaneIntersection()"), true, TEXT("FPlane.RayPlaneIntersection()"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool TestSegmentPlaneIntersection()"), true, TEXT("FPlane.SegmentPlaneIntersection() out param"));
	}
	void NativePodCopyConstructionKeepsVerifiedLifetime()
	{
		FScopedAngelscriptModule Module(*TestRunner, TEXT("NativePodCopyLifetime"), TEXT(R"AS(
			FBox ReturnCopy(const FBox& Source) { return Source; }
			int CheckPodCopies()
			{
				FBox Original(FVector(1, 2, 3), FVector(4, 5, 6));
				FBox Local = Original;
				FBox Expanded = Original.ExpandBy(FVector(2, 2, 2));
				FBox Returned = ReturnCopy(Local);
				return Local.Min.Equals(FVector(1, 2, 3), 0.001)
					&& Expanded.Min.Equals(FVector(-1, 0, 1), 0.001)
					&& Returned.Max.Equals(FVector(4, 5, 6), 0.001) ? 1 : 0;
			}
		)AS"));
		ASSERT_THAT(IsTrue(Module.IsValid()));
		if (!Module.IsValid()) return;
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Module.GetModule(), TEXT("int CheckPodCopies()"),
			TEXT("Native POD local, returned and call-result copies must retain verified construction ownership"), 1)));
	}

	void NativeNearlyEqualUsesBothScalarWidths()
	{
		FScopedAngelscriptModule Module(*TestRunner, TEXT("NativeNearlyEqualWidths"), TEXT(R"AS(
			int CheckNearlyEqual()
			{
				int Score = 0;
				if (FMath::IsNearlyEqual(1.0, 1.0005, 0.001)) Score += 1;
				if (FMath::IsNearlyEqual(1.0f, 1.0005f, 0.001f)) Score += 2;
				if (FMath::IsNearlyEqual(1.0, 2.0, 0.01)) Score += 4;
				return Score;
			}
		)AS"));
		ASSERT_THAT(IsTrue(Module.IsValid()));
		if (!Module.IsValid()) return;
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Module.GetModule(), TEXT("int CheckNearlyEqual()"),
			TEXT("Native nearly-equal overloads must preserve float32 and float64 behavior"), 3)));
	}
};

TEST_CASE("AngelscriptBind.Bindings.GeometricValueCoverage.FTransformConstruction", "[Bindings][GeometricValueCoverage]")
{
	FBindFixture_RuntimeGeometricValueCoverageTests_GeometricValueCoverage_0 FixtureInstance;
	FixtureInstance.FTransformConstruction();
}
TEST_CASE("AngelscriptBind.Bindings.GeometricValueCoverage.FTransformOperations", "[Bindings][GeometricValueCoverage]")
{
	FBindFixture_RuntimeGeometricValueCoverageTests_GeometricValueCoverage_0 FixtureInstance;
	FixtureInstance.FTransformOperations();
}
TEST_CASE("AngelscriptBind.Bindings.GeometricValueCoverage.Vector4IntPointIntVectorExpressions", "[Bindings][GeometricValueCoverage]")
{
	FBindFixture_RuntimeGeometricValueCoverageTests_GeometricValueCoverage_0 FixtureInstance;
	FixtureInstance.Vector4IntPointIntVectorExpressions();
}
TEST_CASE("AngelscriptBind.Bindings.GeometricValueCoverage.FMatrixReturnApiCompiles", "[Bindings][GeometricValueCoverage]")
{
	FBindFixture_RuntimeGeometricValueCoverageTests_GeometricValueCoverage_0 FixtureInstance;
	FixtureInstance.FMatrixReturnApiCompiles();
}
TEST_CASE("AngelscriptBind.Bindings.GeometricValueCoverage.FBoxOperations", "[Bindings][GeometricValueCoverage]")
{
	FBindFixture_RuntimeGeometricValueCoverageTests_GeometricValueCoverage_0 FixtureInstance;
	FixtureInstance.FBoxOperations();
}
TEST_CASE("AngelscriptBind.Bindings.GeometricValueCoverage.FBox2DUnsupportedBoundary", "[Bindings][GeometricValueCoverage]")
{
	FBindFixture_RuntimeGeometricValueCoverageTests_GeometricValueCoverage_0 FixtureInstance;
	FixtureInstance.FBox2DUnsupportedBoundary();
}
TEST_CASE("AngelscriptBind.Bindings.GeometricValueCoverage.FPlaneOperations", "[Bindings][GeometricValueCoverage]")
{
	FBindFixture_RuntimeGeometricValueCoverageTests_GeometricValueCoverage_0 FixtureInstance;
	FixtureInstance.FPlaneOperations();
}
TEST_CASE("AngelscriptBind.Bindings.GeometricValueCoverage.NativePodCopyConstructionKeepsVerifiedLifetime", "[Bindings][GeometricValueCoverage]")
{
	FBindFixture_RuntimeGeometricValueCoverageTests_GeometricValueCoverage_0 FixtureInstance;
	FixtureInstance.NativePodCopyConstructionKeepsVerifiedLifetime();
}
TEST_CASE("AngelscriptBind.Bindings.GeometricValueCoverage.NativeNearlyEqualUsesBothScalarWidths", "[Bindings][GeometricValueCoverage]")
{
	FBindFixture_RuntimeGeometricValueCoverageTests_GeometricValueCoverage_0 FixtureInstance;
	FixtureInstance.NativeNearlyEqualUsesBothScalarWidths();
}

#endif
