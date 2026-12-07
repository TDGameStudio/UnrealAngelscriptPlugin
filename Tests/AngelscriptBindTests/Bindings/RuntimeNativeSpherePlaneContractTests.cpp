#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeNativeSpherePlaneContractTests_NativeSpherePlaneContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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
    void ExpectRun(const TCHAR* Source)
    {
        FScopedAngelscriptModule Module(*TestRunner,TEXT("ASNativeSpherePlaneContract"),Source);
        ASSERT_THAT(IsTrue(Module.IsValid())); if(!Module.IsValid())return;
        ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner,Module.GetModule(),TEXT("int Run()"),TEXT("Native sphere/plane contract"),1)));
    }
    void DoublePlaneCoefficientsCopyAndSignedDistanceUseNativeStorage()
    { ExpectRun(TEXT("int Run() { FPlane Original(FVector(0.0,0.0,5.0),FVector(0.0,0.0,1.0)); FPlane Copy=Original; Copy.W=7.0; return Original.X==0.0 && Original.Y==0.0 && Original.Z==1.0 && Original.W==5.0 && Copy.W==7.0 && Original.PlaneDot(FVector(0.0,0.0,8.0))==3.0 && Original.PlaneDot(FVector(0.0,0.0,2.0))==-3.0?1:0; }")); }
    void FloatPlaneCoefficientsWriteBackToTheCorrectNativeOffsets()
    { ExpectRun(TEXT("int Run() { FPlane4f Original(FVector3f(0.0f,0.0f,5.0f),FVector3f(0.0f,0.0f,1.0f)); FPlane4f Copy=Original; Copy.X=2.0f; Copy.Y=3.0f; return Original.X==0.0f && Original.Y==0.0f && Original.Z==1.0f && Original.W==5.0f && Copy.X==2.0f && Copy.Y==3.0f && Copy.PlaneDot(FVector3f(3.0f,0.0f,7.0f))==8.0f?1:0; }")); }
    void ThreePointConstructorsProduceTheExpectedPlaneInBothPrecisions()
    { ExpectRun(TEXT("int Run() { FPlane Double(FVector(0.0,0.0,2.0),FVector(1.0,0.0,2.0),FVector(0.0,1.0,2.0)); FPlane4f Single(FVector3f(0.0f,0.0f,2.0f),FVector3f(1.0f,0.0f,2.0f),FVector3f(0.0f,1.0f,2.0f)); return FMath::Abs(Double.PlaneDot(FVector(0.5,0.5,2.0)))<0.00001 && FMath::Abs(Single.PlaneDot(FVector3f(0.5f,0.5f,2.0f)))<0.00001f && Double.GetOrigin().Equals(FVector(0.0,0.0,2.0),0.00001) && Single.GetOrigin().Equals(FVector3f(0.0f,0.0f,2.0f),0.00001f)?1:0; }")); }
    void CrossPrecisionPlaneConstructorsPreserveExactCoefficients()
    { ExpectRun(TEXT("int Run() { FPlane Original(FVector(1.25,2.5,3.75),FVector(0.0,0.0,1.0)); FPlane4f Single(Original); FPlane Restored(Single); return Restored.X==Original.X && Restored.Y==Original.Y && Restored.Z==Original.Z && Restored.W==Original.W && Single.W==3.75f?1:0; }")); }
    void NormalsBorrowedFromTemporaryPlanesRemainValidThroughValueCopy()
    { ExpectRun(TEXT("int Run() { FVector Double=FPlane(FVector(0.0,0.0,5.0),FVector(0.0,0.0,1.0)).GetNormal(); FVector3f Single=FPlane4f(FVector3f(0.0f,0.0f,5.0f),FVector3f(0.0f,0.0f,1.0f)).GetNormal(); return Double.Equals(FVector(0.0,0.0,1.0),0.00001) && Single.Equals(FVector3f(0.0f,0.0f,1.0f),0.00001f)?1:0; }")); }
    void DoublePlaneRayAndSegmentHelpersWriteTheRealIntersection()
    { ExpectRun(TEXT("int Run() { FPlane Plane(FVector(0.0,0.0,5.0),FVector(0.0,0.0,1.0)); FVector Ray=Plane.RayPlaneIntersection(FVector(0.0,0.0,10.0),FVector(0.0,0.0,-1.0)); FVector Hit; bool Crossed=Plane.SegmentPlaneIntersection(FVector(0.0,0.0,0.0),FVector(0.0,0.0,10.0),Hit); FVector Unused; bool Missed=Plane.SegmentPlaneIntersection(FVector(0.0,0.0,0.0),FVector(0.0,0.0,1.0),Unused); return Ray.Equals(FVector(0.0,0.0,5.0),0.00001) && Crossed && Hit.Equals(Ray,0.00001) && !Missed?1:0; }")); }
    void PlaneArraysAndFunctionReturnsPreserveCoefficientValueOwnership()
    { ExpectRun(TEXT("FPlane Make(double Height) { return FPlane(FVector(0.0,0.0,Height),FVector(0.0,0.0,1.0)); } FPlane4f MakeSmall(float32 Height) { return FPlane4f(FVector3f(0.0f,0.0f,Height),FVector3f(0.0f,0.0f,1.0f)); } int Run() { TArray<FPlane> Double; Double.Add(Make(5.0)); FPlane Copy=Double[0]; Copy.W=7.0; TArray<FPlane4f> Single; Single.Add(MakeSmall(3.75f)); return Double[0].W==5.0 && Copy.W==7.0 && Single[0].W==3.75f && Single[0].PlaneDot(FVector3f(0.0f,0.0f,4.75f))==1.0f?1:0; }")); }
    void SpherePrecisionDefaultsAndNativeContainmentRemainConsistent()
    { ExpectRun(TEXT("int Run() { FSphere Double(FVector(0.0),2.0); FSphere3f Single(Double); FSphere3f Large(FVector3f(0.0f),4.0f); FSphere3f Far(FVector3f(100.0f,0.0f,0.0f),1.0f); return Double.IsInside(FVector(1.0,0.0,0.0)) && !Double.IsInside(FVector(3.0,0.0,0.0)) && Single.W==2.0f && Single.IsInside(Large) && !Single.Intersects(Far)?1:0; }")); }
};

TEST_CASE("AngelscriptBind.Bindings.NativeSpherePlaneContracts.DoublePlaneCoefficientsCopyAndSignedDistanceUseNativeStorage", "[Bindings][NativeSpherePlaneContracts]")
{
	FBindFixture_RuntimeNativeSpherePlaneContractTests_NativeSpherePlaneContracts_0 FixtureInstance;
	FixtureInstance.DoublePlaneCoefficientsCopyAndSignedDistanceUseNativeStorage();
}
TEST_CASE("AngelscriptBind.Bindings.NativeSpherePlaneContracts.FloatPlaneCoefficientsWriteBackToTheCorrectNativeOffsets", "[Bindings][NativeSpherePlaneContracts]")
{
	FBindFixture_RuntimeNativeSpherePlaneContractTests_NativeSpherePlaneContracts_0 FixtureInstance;
	FixtureInstance.FloatPlaneCoefficientsWriteBackToTheCorrectNativeOffsets();
}
TEST_CASE("AngelscriptBind.Bindings.NativeSpherePlaneContracts.ThreePointConstructorsProduceTheExpectedPlaneInBothPrecisions", "[Bindings][NativeSpherePlaneContracts]")
{
	FBindFixture_RuntimeNativeSpherePlaneContractTests_NativeSpherePlaneContracts_0 FixtureInstance;
	FixtureInstance.ThreePointConstructorsProduceTheExpectedPlaneInBothPrecisions();
}
TEST_CASE("AngelscriptBind.Bindings.NativeSpherePlaneContracts.CrossPrecisionPlaneConstructorsPreserveExactCoefficients", "[Bindings][NativeSpherePlaneContracts]")
{
	FBindFixture_RuntimeNativeSpherePlaneContractTests_NativeSpherePlaneContracts_0 FixtureInstance;
	FixtureInstance.CrossPrecisionPlaneConstructorsPreserveExactCoefficients();
}
TEST_CASE("AngelscriptBind.Bindings.NativeSpherePlaneContracts.NormalsBorrowedFromTemporaryPlanesRemainValidThroughValueCopy", "[Bindings][NativeSpherePlaneContracts]")
{
	FBindFixture_RuntimeNativeSpherePlaneContractTests_NativeSpherePlaneContracts_0 FixtureInstance;
	FixtureInstance.NormalsBorrowedFromTemporaryPlanesRemainValidThroughValueCopy();
}
TEST_CASE("AngelscriptBind.Bindings.NativeSpherePlaneContracts.DoublePlaneRayAndSegmentHelpersWriteTheRealIntersection", "[Bindings][NativeSpherePlaneContracts]")
{
	FBindFixture_RuntimeNativeSpherePlaneContractTests_NativeSpherePlaneContracts_0 FixtureInstance;
	FixtureInstance.DoublePlaneRayAndSegmentHelpersWriteTheRealIntersection();
}
TEST_CASE("AngelscriptBind.Bindings.NativeSpherePlaneContracts.PlaneArraysAndFunctionReturnsPreserveCoefficientValueOwnership", "[Bindings][NativeSpherePlaneContracts]")
{
	FBindFixture_RuntimeNativeSpherePlaneContractTests_NativeSpherePlaneContracts_0 FixtureInstance;
	FixtureInstance.PlaneArraysAndFunctionReturnsPreserveCoefficientValueOwnership();
}
TEST_CASE("AngelscriptBind.Bindings.NativeSpherePlaneContracts.SpherePrecisionDefaultsAndNativeContainmentRemainConsistent", "[Bindings][NativeSpherePlaneContracts]")
{
	FBindFixture_RuntimeNativeSpherePlaneContractTests_NativeSpherePlaneContracts_0 FixtureInstance;
	FixtureInstance.SpherePrecisionDefaultsAndNativeContainmentRemainConsistent();
}

#endif
