#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeNativeBoxBoundsContractTests_NativeBoxBoundsContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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
        FScopedAngelscriptModule Module(*TestRunner,TEXT("ASNativeBoxBoundsContract"),Source);
        ASSERT_THAT(IsTrue(Module.IsValid())); if(!Module.IsValid())return;
        ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner,Module.GetModule(),TEXT("int Run()"),TEXT("Native box/bounds contract"),1)));
    }
    void FloatBoxComponentsIndexAndCenterExtentOutputsUseNativeStorage()
    { ExpectRun(TEXT("int Run() { FBox3f Box(FVector3f(0.0f,0.0f,0.0f),FVector3f(4.0f,6.0f,8.0f)); FVector3f Center; FVector3f Extent; Box.GetCenterAndExtents(Center,Extent); if(!Center.Equals(FVector3f(2.0f,3.0f,4.0f),0.00001f) || !Extent.Equals(Center,0.00001f)) return -1; Box[0]=FVector3f(-2.0f,-4.0f,-6.0f); Box[1].X=10.0f; return Box.Min.X==-2.0f && Box.Min.Y==-4.0f && Box.Min.Z==-6.0f && Box.Max.X==10.0f?1:0; }")); }
    void FloatBoxUnionClosestPointAndBoundaryQueriesUseNativeMethods()
    { ExpectRun(TEXT("int Run() { FBox3f Box; Box+=FVector3f(-1.0f,-2.0f,-3.0f); Box+=FVector3f(1.0f,2.0f,3.0f); FBox3f Extra(FVector3f(0.0f,0.0f,0.0f),FVector3f(4.0f,4.0f,4.0f)); FBox3f Union=Box+Extra; FVector3f Nearest=Box.GetClosestPointTo(FVector3f(9.0f,0.0f,0.0f)); return Nearest.Equals(FVector3f(1.0f,0.0f,0.0f),0.00001f) && Box.IsInside(FVector3f(0.0f)) && Box.IsInsideOrOn(Box.Max) && !Box.IsInside(Box.Max) && Box.Intersect(Extra) && Union.Max.X==4.0f?1:0; }")); }
    void DoubleBoundsBoxSphereAndPointConstructorsPreserveNativeValues()
    { ExpectRun(TEXT("int Run() { FBox Box(FVector(-2.0,-4.0,-6.0),FVector(2.0,4.0,6.0)); FSphere Sphere(FVector(0.0),10.0); FBoxSphereBounds FromBox(Box); FBoxSphereBounds FromSphere(Sphere); FBoxSphereBounds Combined(Box,Sphere); TArray<FVector> Points; Points.Add(FVector(-2.0,-4.0,-6.0)); Points.Add(FVector(2.0,4.0,6.0)); FBoxSphereBounds FromPoints(Points); return FromBox.Origin.Equals(FVector(0.0),0.00001) && FromBox.BoxExtent.Equals(FVector(2.0,4.0,6.0),0.00001) && FromSphere.SphereRadius==10.0 && Combined.SphereRadius>0.0 && FromPoints.BoxExtent.Equals(FromBox.BoxExtent,0.00001)?1:0; }")); }
    void FloatBoundsConstructorsAndAccessorsPreserveFloatLayouts()
    { ExpectRun(TEXT("int Run() { FBox3f Box(FVector3f(-2.0f,-4.0f,-6.0f),FVector3f(2.0f,4.0f,6.0f)); FSphere3f Sphere(FVector3f(0.0f),10.0f); FBoxSphereBounds3f FromBox(Box); FBoxSphereBounds3f FromSphere(Sphere); FBoxSphereBounds3f Combined(Box,Sphere); TArray<FVector3f> Points; Points.Add(Box.Min); Points.Add(Box.Max); FBoxSphereBounds3f FromPoints(Points); return FromBox.GetBox().Min.Equals(Box.Min,0.00001f) && FromSphere.GetSphere().W==10.0f && Combined.SphereRadius>0.0f && FromPoints.Origin.Equals(FVector3f(0.0f),0.00001f) && FromPoints.GetBoxExtrema(1).Equals(Box.Max,0.00001f)?1:0; }")); }
    void BoundsCrossPrecisionConstructorsRoundTripExactComponents()
    { ExpectRun(TEXT("int Run() { FBoxSphereBounds Original(FVector(1.25,2.5,3.75),FVector(4.0,5.0,6.0),8.0); FBoxSphereBounds3f Single(Original); FBoxSphereBounds Restored(Single); return Restored==Original && Single.Origin.X==1.25f && Single.Origin.Y==2.5f && Single.Origin.Z==3.75f && Single.BoxExtent.X==4.0f && Single.SphereRadius==8.0f?1:0; }")); }
    void FloatAndDoubleIntersectionDefaultsUseTheNativePrecision()
    { ExpectRun(TEXT("int Run() { FBoxSphereBounds A(FVector(0.0),FVector(1.0),1.0); FBoxSphereBounds Far(FVector(100.0,0.0,0.0),FVector(1.0),1.0); FBoxSphereBounds3f B(FVector3f(0.0f),FVector3f(1.0f),1.0f); FBoxSphereBounds3f Far3f(FVector3f(100.0f,0.0f,0.0f),FVector3f(1.0f),1.0f); return FBoxSphereBounds::SpheresIntersect(A,A) && !FBoxSphereBounds::SpheresIntersect(A,Far) && FBoxSphereBounds::BoxesIntersect(A,A) && !FBoxSphereBounds::BoxesIntersect(A,Far) && FBoxSphereBounds3f::SpheresIntersect(B,B) && !FBoxSphereBounds3f::SpheresIntersect(B,Far3f) && FBoxSphereBounds3f::BoxesIntersect(B,B) && !FBoxSphereBounds3f::BoxesIntersect(B,Far3f)?1:0; }")); }
    void BoundsUnionExpansionAndTranslationUseOwningNativeTransforms()
    { ExpectRun(TEXT("int Run() { FBoxSphereBounds A(FVector(0.0),FVector(1.0),1.0); FBoxSphereBounds B(FVector(2.0,0.0,0.0),FVector(1.0),1.0); FBoxSphereBounds Union=A+B; FBoxSphereBounds Expanded=A.ExpandBy(2.0); FBoxSphereBounds Moved=A.TransformBy(FTransform(FVector(5.0,6.0,7.0))); FBoxSphereBounds3f Small(FVector3f(0.0f),FVector3f(1.0f),1.0f); FBoxSphereBounds3f MovedSmall=Small.TransformBy(FTransform3f(FVector3f(5.0f,6.0f,7.0f))); FBox3f Box(FVector3f(0.0f),FVector3f(2.0f)); FBox3f Shifted=Box.TransformBy(FTransform3f(FVector3f(5.0f,6.0f,7.0f))); return Union.Origin.X==1.0 && Union.BoxExtent.X==2.0 && Expanded.BoxExtent.X==3.0 && Expanded.SphereRadius==3.0 && Moved.Origin.Equals(FVector(5.0,6.0,7.0),0.00001) && MovedSmall.Origin.Equals(FVector3f(5.0f,6.0f,7.0f),0.00001f) && Shifted.Min.Equals(FVector3f(5.0f,6.0f,7.0f),0.00001f)?1:0; }")); }
    void ArraysAndFunctionReturnsKeepBoundsValueOwnership()
    { ExpectRun(TEXT("FBoxSphereBounds3f Make(float32 X) { return FBoxSphereBounds3f(FVector3f(X,2.0f,3.0f),FVector3f(4.0f),8.0f); } int Run() { TArray<FBoxSphereBounds3f> Bounds; Bounds.Add(Make(1.25f)); FBoxSphereBounds3f Copy=Bounds[0]; Copy.Origin.X=9.0f; TArray<FBox3f> Boxes; FBox3f Box(FVector3f(0.0f),FVector3f(2.0f)); Boxes.Add(Box); return Bounds[0].Origin.X==1.25f && Copy.Origin.X==9.0f && Bounds.Contains(Make(1.25f)) && Boxes.Contains(Box)?1:0; }")); }
    void FloatSphereDependencyUsesTypedDefaultsAndNativeGeometry()
    { ExpectRun(TEXT("int Run() { FSphere3f Zero; FSphere3f Sphere(FVector3f(0.0f),2.0f); FSphere3f Copy(Sphere); FSphere3f Large(FVector3f(0.0f),4.0f); FSphere3f Far(FVector3f(100.0f,0.0f,0.0f),1.0f); return Zero.W==0.0f && Zero.Center.Equals(FVector3f(0.0f),0.00001f) && Sphere.Equals(Copy) && Sphere.IsInside(Large) && !Sphere.Intersects(Far) && Sphere.GetVolume()>30.0f?1:0; }")); }
    void FloatVectorDependencyKeepsIndexReferencesAndNormalization()
    { ExpectRun(TEXT("int Run() { FVector3f Value(3.0f,0.0f,4.0f); float32& Z=Value[2]; Z=8.0f; if(Value.Z!=8.0f) return -1; FVector3f Unit=FVector3f(3.0f,0.0f,4.0f).GetSafeNormal(); return Unit.IsNormalized() && FMath::Abs(Unit.Size()-1.0f)<0.00001f && FVector3f(1.0f).AllComponentsEqual()?1:0; }")); }
};

TEST_CASE("AngelscriptBind.Bindings.NativeBoxBoundsContracts.FloatBoxComponentsIndexAndCenterExtentOutputsUseNativeStorage", "[Bindings][NativeBoxBoundsContracts]")
{
	FBindFixture_RuntimeNativeBoxBoundsContractTests_NativeBoxBoundsContracts_0 FixtureInstance;
	FixtureInstance.FloatBoxComponentsIndexAndCenterExtentOutputsUseNativeStorage();
}
TEST_CASE("AngelscriptBind.Bindings.NativeBoxBoundsContracts.FloatBoxUnionClosestPointAndBoundaryQueriesUseNativeMethods", "[Bindings][NativeBoxBoundsContracts]")
{
	FBindFixture_RuntimeNativeBoxBoundsContractTests_NativeBoxBoundsContracts_0 FixtureInstance;
	FixtureInstance.FloatBoxUnionClosestPointAndBoundaryQueriesUseNativeMethods();
}
TEST_CASE("AngelscriptBind.Bindings.NativeBoxBoundsContracts.DoubleBoundsBoxSphereAndPointConstructorsPreserveNativeValues", "[Bindings][NativeBoxBoundsContracts]")
{
	FBindFixture_RuntimeNativeBoxBoundsContractTests_NativeBoxBoundsContracts_0 FixtureInstance;
	FixtureInstance.DoubleBoundsBoxSphereAndPointConstructorsPreserveNativeValues();
}
TEST_CASE("AngelscriptBind.Bindings.NativeBoxBoundsContracts.FloatBoundsConstructorsAndAccessorsPreserveFloatLayouts", "[Bindings][NativeBoxBoundsContracts]")
{
	FBindFixture_RuntimeNativeBoxBoundsContractTests_NativeBoxBoundsContracts_0 FixtureInstance;
	FixtureInstance.FloatBoundsConstructorsAndAccessorsPreserveFloatLayouts();
}
TEST_CASE("AngelscriptBind.Bindings.NativeBoxBoundsContracts.BoundsCrossPrecisionConstructorsRoundTripExactComponents", "[Bindings][NativeBoxBoundsContracts]")
{
	FBindFixture_RuntimeNativeBoxBoundsContractTests_NativeBoxBoundsContracts_0 FixtureInstance;
	FixtureInstance.BoundsCrossPrecisionConstructorsRoundTripExactComponents();
}
TEST_CASE("AngelscriptBind.Bindings.NativeBoxBoundsContracts.FloatAndDoubleIntersectionDefaultsUseTheNativePrecision", "[Bindings][NativeBoxBoundsContracts]")
{
	FBindFixture_RuntimeNativeBoxBoundsContractTests_NativeBoxBoundsContracts_0 FixtureInstance;
	FixtureInstance.FloatAndDoubleIntersectionDefaultsUseTheNativePrecision();
}
TEST_CASE("AngelscriptBind.Bindings.NativeBoxBoundsContracts.BoundsUnionExpansionAndTranslationUseOwningNativeTransforms", "[Bindings][NativeBoxBoundsContracts]")
{
	FBindFixture_RuntimeNativeBoxBoundsContractTests_NativeBoxBoundsContracts_0 FixtureInstance;
	FixtureInstance.BoundsUnionExpansionAndTranslationUseOwningNativeTransforms();
}
TEST_CASE("AngelscriptBind.Bindings.NativeBoxBoundsContracts.ArraysAndFunctionReturnsKeepBoundsValueOwnership", "[Bindings][NativeBoxBoundsContracts]")
{
	FBindFixture_RuntimeNativeBoxBoundsContractTests_NativeBoxBoundsContracts_0 FixtureInstance;
	FixtureInstance.ArraysAndFunctionReturnsKeepBoundsValueOwnership();
}
TEST_CASE("AngelscriptBind.Bindings.NativeBoxBoundsContracts.FloatSphereDependencyUsesTypedDefaultsAndNativeGeometry", "[Bindings][NativeBoxBoundsContracts]")
{
	FBindFixture_RuntimeNativeBoxBoundsContractTests_NativeBoxBoundsContracts_0 FixtureInstance;
	FixtureInstance.FloatSphereDependencyUsesTypedDefaultsAndNativeGeometry();
}
TEST_CASE("AngelscriptBind.Bindings.NativeBoxBoundsContracts.FloatVectorDependencyKeepsIndexReferencesAndNormalization", "[Bindings][NativeBoxBoundsContracts]")
{
	FBindFixture_RuntimeNativeBoxBoundsContractTests_NativeBoxBoundsContracts_0 FixtureInstance;
	FixtureInstance.FloatVectorDependencyKeepsIndexReferencesAndNormalization();
}

#endif
