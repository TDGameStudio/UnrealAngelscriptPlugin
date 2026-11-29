#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeMatrixBindingsCoverageTests_MatrixBindingsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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
            if (!Test.TestTrue(TEXT("Original input module should compile"), Ready)) return;
            Module = Runtime.CompiledOwner->GetScriptEngine()->GetModule(TCHAR_TO_UTF8(Name));
            Test.TestNotNull(TEXT("Find the published original input module"), Module);
        }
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
    struct FExpectedGlobalInt { const TCHAR* Declaration; const TCHAR* Label; int32 Expected; };
    static bool ExpectGlobalInt(FAutomationTestBase& Test, asIScriptModule& Module, const TCHAR* Declaration, const TCHAR* Label, int32 Expected)
    { return ExecuteAndExpectInt(Test, Module, Declaration, Label, Expected); }
    static bool ExpectGlobalInts(FAutomationTestBase& Test, asIScriptModule& Module, TConstArrayView<FExpectedGlobalInt> Cases)
    {
        bool Passed = true;
        for (const auto& Case : Cases) Passed &= ExpectGlobalInt(Test, Module, Case.Declaration, Case.Label, Case.Expected);
        return Passed;
    }
    static bool ExpectGlobalReturnBool(FAutomationTestBase& Test, asIScriptModule& Module, const TCHAR* Declaration, const TCHAR* Label, bool Expected)
    {
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test, Module, Declaration);
        return Invoke.IsValid() && Test.TestEqual(Label, Invoke.CallAndReturn<bool>(!Expected), Expected);
    }
    static bool ExpectGlobalIntAtLeast(FAutomationTestBase& Test, asIScriptModule& Module, const TCHAR* Declaration, const TCHAR* Label, int32 Minimum)
    {
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test, Module, Declaration);
        return Invoke.IsValid() && Test.TestTrue(Label, Invoke.CallAndReturn<int32>(MIN_int32) >= Minimum);
    }

public:
	void MatrixValueOperations()
	{

		FScopedAngelscriptModule ModuleScope(*TestRunner, TEXT("ASMatrix_ValueOperations"), TEXT(R"AS(
			int MatrixValueOperations()
			{
				FMatrix Matrix = FMatrix::Zero();
				Matrix.SetIdentity();
				Matrix.SetOrigin(FVector(10.0, 20.0, 30.0));

				FVector4 Position = Matrix.TransformPosition(FVector(1.0, 2.0, 3.0));
				FVector4 Vector = Matrix.TransformVector(FVector(1.0, 2.0, 3.0));
				if (Position.X != 11.0 || Position.Y != 22.0 || Position.Z != 33.0 || Position.W != 1.0
					|| Vector.X != 1.0 || Vector.Y != 2.0 || Vector.Z != 3.0 || Vector.W != 0.0)
				{
					return 10;
				}

				FVector XAxis;
				FVector YAxis;
				FVector ZAxis;
				Matrix.GetScaledAxes(XAxis, YAxis, ZAxis);
				Matrix.SetAxis(0, FVector(2.0, 0.0, 0.0));
				Matrix.SetColumn(3, FVector(10.0, 20.0, 30.0));
				FMatrix Product = Matrix * FMatrix::Identity();
				FMatrix Weighted = Product * 0.5;
				FMatrix Inverse = Product.InverseFast();
				FPlane NearPlane;
				Product.GetFrustumNearPlane(NearPlane);

				return Matrix.GetOrigin() == FVector(10.0, 20.0, 30.0)
					&& XAxis == FVector(1.0, 0.0, 0.0)
					&& Weighted.GetMaximumAxisScale() == 1.0
					&& Inverse.ContainsNaN() == false
					&& Product.ComputeHash() != 0 ? 1 : 20;
			}
			)AS"));
		if (!ModuleScope.IsValid())
		{
			return;
		}

		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, ModuleScope.GetModule(), TEXT("int MatrixValueOperations()"), TEXT("FMatrix should expose UE 5.8 matrix operations with FVector4 transform results"), 1),
			TEXT("FMatrix operations should be callable from AngelScript")));
	}
};

TEST_CASE("AngelscriptBind.Bindings.MatrixBindingsCoverage.MatrixValueOperations", "[Bindings][MatrixBindingsCoverage]")
{
	FBindFixture_RuntimeMatrixBindingsCoverageTests_MatrixBindingsCoverage_0 FixtureInstance;
	FixtureInstance.MatrixValueOperations();
}

#endif
