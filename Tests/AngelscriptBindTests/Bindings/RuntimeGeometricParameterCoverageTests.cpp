#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "Math/Box.h"
#include "Math/Plane.h"
#include "Math/IntPoint.h"
#include "Math/IntVector.h"

#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeGeometricParameterCoverageTests_GeometricParameterCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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

	void GeometricStructFunctionParametersAndReturns()
	{

		FScopedAngelscriptModule ScopedModule(*TestRunner, TEXT("ASCovMathGeom_FunctionParameters"), TEXT(R"AS(
		FBox TranslateBox(FBox Value, const FVector&in Offset)
		{
			return Value.ShiftBy(Offset);
		}

		double ReadBoxVolume(const FBox&in Value)
		{
			return Value.GetVolume();
		}

		double SumBoxArrayVolumes(const TArray<FBox>&in Values)
		{
			double Total = 0.0;
			for (int Index = 0; Index < Values.Num(); ++Index)
			{
				Total += Values[Index].GetVolume();
			}
			return Total;
		}

		double ReadBoxMapVolume(const TMap<int, FBox>&in Values, int Key)
		{
			if (!Values.Contains(Key))
			{
				return -1.0;
			}

			return Values[Key].GetVolume();
		}

		FPlane OffsetPlane(FPlane Value, double Offset)
		{
			FVector Normal = Value.GetNormal();
			return FPlane(Value.GetOrigin() + Normal * Offset, Normal);
		}

		double ReadPlaneDistance(const FPlane&in Value, const FVector&in Point)
		{
			return Value.PlaneDot(Point);
		}

		double SumPlaneDistances(const TArray<FPlane>&in Values, const FVector&in Point)
		{
			double Total = 0.0;
			for (int Index = 0; Index < Values.Num(); ++Index)
			{
				Total += Values[Index].PlaneDot(Point);
			}
			return Total;
		}

		FIntPoint SumIntPoints(const TArray<FIntPoint>&in Values)
		{
			FIntPoint Total;
			for (int Index = 0; Index < Values.Num(); ++Index)
			{
				Total += Values[Index];
			}
			return Total;
		}

		FIntVector SumIntVectorMap(const TMap<int, FIntVector>&in Values)
		{
			FIntVector Total;
			if (Values.Contains(1))
			{
				Total += Values[1];
			}
			if (Values.Contains(2))
			{
				Total += Values[2];
			}
			return Total;
		}
		)AS"));
		asIScriptModule* Module = ScopedModule.Get();
		ASSERT_THAT(IsNotNull(Module, TEXT("geometric struct function parameter module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		{
			AngelscriptBoundValueTest::FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FBox TranslateBox(FBox, const FVector&in)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("TranslateBox should resolve")));
			if (!Invoker.IsValid())
			{
				return;
			}

			FBox Input(FVector(1, 2, 3), FVector(4, 5, 6));
			const FVector Offset(10, 20, 30);
			Invoker.AddArgStruct(Input);
			Invoker.AddArgRef(Offset);
			FBox Result;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result), TEXT("TranslateBox should execute")));
			ASSERT_THAT(IsTrue(Result.Min.Equals(FVector(11, 22, 33), 0.001), TEXT("FBox value parameter should translate Min")));
			ASSERT_THAT(IsTrue(Result.Max.Equals(FVector(14, 25, 36), 0.001), TEXT("FBox value parameter should translate Max")));
		}

		{
			AngelscriptBoundValueTest::FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("double ReadBoxVolume(const FBox&in)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("ReadBoxVolume should resolve")));
			if (!Invoker.IsValid())
			{
				return;
			}

			const FBox Input(FVector(0, 0, 0), FVector(2, 3, 4));
			Invoker.AddArgRef(Input);
			const double Result = Invoker.CallAndReturn<double>(-1.0);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Result, 24.0, 0.001), TEXT("const FBox&in parameter should read volume")));
		}

		{
			AngelscriptBoundValueTest::FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("double SumBoxArrayVolumes(const TArray<FBox>&in)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("SumBoxArrayVolumes should resolve")));
			if (!Invoker.IsValid())
			{
				return;
			}

			TArray<FBox> Values;
			Values.Add(FBox(FVector(0, 0, 0), FVector(1, 2, 3)));
			Values.Add(FBox(FVector(0, 0, 0), FVector(2, 3, 4)));
			Invoker.AddArgRef(Values);
			const double Result = Invoker.CallAndReturn<double>(-1.0);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Result, 30.0, 0.001), TEXT("const TArray<FBox>&in should pass box values")));
		}

		{
			AngelscriptBoundValueTest::FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("double ReadBoxMapVolume(const TMap<int, FBox>&in, int)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("ReadBoxMapVolume should resolve")));
			if (!Invoker.IsValid())
			{
				return;
			}

			TMap<int32, FBox> Values;
			Values.Add(3, FBox(FVector(0, 0, 0), FVector(3, 4, 5)));
			const int32 Key = 3;
			Invoker.AddArgRef(Values);
			Invoker.AddArg(Key);
			const double Result = Invoker.CallAndReturn<double>(-1.0);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Result, 60.0, 0.001), TEXT("const TMap<int, FBox>&in should pass map values")));
		}

		{
			AngelscriptBoundValueTest::FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FPlane OffsetPlane(FPlane, double)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("OffsetPlane should resolve")));
			if (!Invoker.IsValid())
			{
				return;
			}

			FPlane Input(FVector(0, 0, 10), FVector(0, 0, 1));
			const double Offset = 5.0;
			Invoker.AddArgStruct(Input);
			Invoker.AddArg(Offset);
			FPlane Result;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result), TEXT("OffsetPlane should execute")));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Result.W, 15.0, 0.001), TEXT("FPlane value parameter should return offset plane")));
		}

		{
			AngelscriptBoundValueTest::FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("double ReadPlaneDistance(const FPlane&in, const FVector&in)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("ReadPlaneDistance should resolve")));
			if (!Invoker.IsValid())
			{
				return;
			}

			const FPlane Plane(FVector(0, 0, 10), FVector(0, 0, 1));
			const FVector Point(0, 0, 25);
			Invoker.AddArgRef(Plane);
			Invoker.AddArgRef(Point);
			const double Result = Invoker.CallAndReturn<double>(-1.0);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Result, 15.0, 0.001), TEXT("const FPlane&in parameter should read plane distance")));
		}

		{
			AngelscriptBoundValueTest::FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("double SumPlaneDistances(const TArray<FPlane>&in, const FVector&in)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("SumPlaneDistances should resolve")));
			if (!Invoker.IsValid())
			{
				return;
			}

			TArray<FPlane> Values;
			Values.Add(FPlane(FVector(0, 0, 2), FVector(0, 0, 1)));
			Values.Add(FPlane(FVector(5, 0, 0), FVector(1, 0, 0)));
			const FVector Point(10, 0, 8);
			Invoker.AddArgRef(Values);
			Invoker.AddArgRef(Point);
			const double Result = Invoker.CallAndReturn<double>(-1.0);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Result, 11.0, 0.001), TEXT("const TArray<FPlane>&in should pass plane values")));
		}

		{
			AngelscriptBoundValueTest::FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FIntPoint SumIntPoints(const TArray<FIntPoint>&in)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("SumIntPoints should resolve")));
			if (!Invoker.IsValid())
			{
				return;
			}

			TArray<FIntPoint> Values;
			Values.Add(FIntPoint(1, 2));
			Values.Add(FIntPoint(3, 4));
			Invoker.AddArgRef(Values);
			FIntPoint Result;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result), TEXT("SumIntPoints should execute")));
			ASSERT_THAT(AreEqual(FIntPoint(4, 6), Result, TEXT("const TArray<FIntPoint>&in should pass int point values")));
		}

		{
			AngelscriptBoundValueTest::FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("FIntVector SumIntVectorMap(const TMap<int, FIntVector>&in)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("SumIntVectorMap should resolve")));
			if (!Invoker.IsValid())
			{
				return;
			}

			TMap<int32, FIntVector> Values;
			Values.Add(1, FIntVector(1, 2, 3));
			Values.Add(2, FIntVector(4, 5, 6));
			Invoker.AddArgRef(Values);
			FIntVector Result;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result), TEXT("SumIntVectorMap should execute")));
			ASSERT_THAT(AreEqual(FIntVector(5, 7, 9), Result, TEXT("const TMap<int, FIntVector>&in should pass int vector values")));
		}
	}
};

TEST_CASE("AngelscriptBind.Bindings.GeometricParameterCoverage.GeometricStructFunctionParametersAndReturns", "[Bindings][GeometricParameterCoverage]")
{
	FBindFixture_RuntimeGeometricParameterCoverageTests_GeometricParameterCoverage_0 FixtureInstance;
	FixtureInstance.GeometricStructFunctionParametersAndReturns();
}

#endif
