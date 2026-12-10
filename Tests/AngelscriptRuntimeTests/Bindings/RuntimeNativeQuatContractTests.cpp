#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeNativeQuatContractTests_NativeQuatContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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
        FScopedAngelscriptModule Module(*TestRunner,TEXT("ASNativeQuatContract"),Source);
        ASSERT_THAT(IsTrue(Module.IsValid())); if(!Module.IsValid())return;
        ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner,Module.GetModule(),TEXT("int Run()"),TEXT("Native quaternion contract"),1)));
    }
    void DefaultExplicitAndZeroNormalizationUseNativeTolerance()
    { ExpectRun(TEXT("int Run() { FQuat Q=FQuat(FVector::UpVector,1.5707963267948966)*3.0; Q.Normalize(); FQuat Explicit=FQuat(FVector::UpVector,1.5707963267948966)*2.0; Explicit.Normalize(0.0); FQuat Zero(0.0,0.0,0.0,0.0); Zero.Normalize(); return Q.IsNormalized() && Explicit.IsNormalized() && Zero.IsIdentity() && FMath::Abs(Q.Size()-1.0)<0.00001 && FMath::Abs(Explicit.SizeSquared()-1.0)<0.00001?1:0; }")); }
    void AngularDistanceTreatsQuaternionSignsAsTheSameRotation()
    { ExpectRun(TEXT("int Run() { FQuat Q(FVector::UpVector,1.5707963267948966); FQuat Opposite=Q*(-1.0); return Q.AngularDistance(Opposite)<0.00001 && FMath::Abs(Q.AngularDistance(FQuat::Identity)-1.5707963267948966)<0.00001?1:0; }")); }
    void ScalarAndComponentCompoundOperatorsPreserveValues()
    { ExpectRun(TEXT("int Run() { FQuat Q(FVector::UpVector,1.5707963267948966); FQuat Working=Q; Working*=3.0; Working=Working/3.0; FQuat Added=Q; Added+=FQuat::Identity; Added-=FQuat::Identity; return Working.Equals(Q,0.00001) && Added.Equals(Q,0.00001)?1:0; }")); }
    void AxisAngleOutOverloadsWriteFloat32AndFloat64()
    { ExpectRun(TEXT("int Run() { FQuat Q(FVector::UpVector,1.5707963267948966); FVector Axis32; FVector Axis64; float32 Angle32=0.0; float64 Angle64=0.0; Q.ToAxisAndAngle(Axis32,Angle32); Q.ToAxisAndAngle(Axis64,Angle64); return Axis32.Equals(FVector::UpVector,0.00001) && Axis64.Equals(FVector::UpVector,0.00001) && FMath::Abs(float64(Angle32)-Angle64)<0.00001 && FMath::Abs(Angle64-1.5707963267948966)<0.00001?1:0; }")); }
    void RotatorAndFloatQuaternionConversionsUseTheirNativeLayouts()
    { ExpectRun(TEXT("int Run() { FRotator Rotation(0.0,90.0,0.0); FQuat FromRotator(Rotation); FQuat FromFactory=FQuat::MakeFromRotator(Rotation); FQuat4f Small(0.0,0.0,0.0,1.0); FQuat FromSmall(Small); return FromRotator.AngularDistance(FromFactory)<0.00001 && FMath::Abs(FromRotator.Rotator().Yaw-90.0)<0.001 && FromSmall.IsIdentity()?1:0; }")); }
    void FullInterpolationHelpersPreserveNormalizedMidpoint()
    { ExpectRun(TEXT("int Run() { FQuat Start=FQuat::Identity; FQuat End(FVector::UpVector,1.5707963267948966); FQuat Half=FQuat::Slerp(Start,End,0.5); FQuat A=FQuat::Slerp_NotNormalized(Start,End,0.5).GetNormalized(); FQuat B=FQuat::SlerpFullPath_NotNormalized(Start,End,0.5).GetNormalized(); FQuat C=FQuat::FastBilerp(Start,End,Start,End,0.5,0.5).GetNormalized(); FQuat D=FQuat::Squad(Start,Start,End,End,0.5); FQuat E=FQuat::SquadFullPath(Start,Start,End,End,0.5); return A.AngularDistance(Half)<0.001 && B.AngularDistance(Half)<0.001 && C.AngularDistance(Half)<0.001 && D.AngularDistance(Half)<0.001 && E.AngularDistance(Half)<0.001?1:0; }")); }
    void DirectionAndStringMethodsUseTheOwningQuaternion()
    { ExpectRun(TEXT("int Run() { FQuat Q(FVector::UpVector,1.5707963267948966); FQuat Parsed; bool Valid=Parsed.InitFromString(\"X=0 Y=0 Z=0 W=1\"); FQuat Between=FQuat::FindBetween(FVector::ForwardVector,FVector::RightVector); FQuat Normals=FQuat::FindBetweenNormals(FVector::ForwardVector,FVector::RightVector); return Valid && Parsed.IsIdentity() && Q.GetRightVector().Equals(Q.GetAxisY(),0.00001) && Q.GetUpVector().Equals(Q.GetAxisZ(),0.00001) && Q.GetRotationAxis().Equals(FVector::UpVector,0.00001) && Between.RotateVector(FVector::ForwardVector).Equals(FVector::RightVector,0.00001) && Normals.AngularDistance(Between)<0.001?1:0; }")); }
    void LogExpAndShortestArcRetainRotationAndSign()
    { ExpectRun(TEXT("int Run() { FQuat Q(FVector::UpVector,1.0); FQuat RoundTrip=Q.Log().Exp(); FQuat Opposite=Q*(-1.0); Opposite.EnforceShortestArcWith(Q); float64 Dot=Opposite.X*Q.X+Opposite.Y*Q.Y+Opposite.Z*Q.Z+Opposite.W*Q.W; return RoundTrip.AngularDistance(Q)<0.00001 && Dot>0.99?1:0; }")); }
};

TEST_CASE("AngelscriptBind.Bindings.NativeQuatContracts.DefaultExplicitAndZeroNormalizationUseNativeTolerance", "[Bindings][NativeQuatContracts]")
{
	FBindFixture_RuntimeNativeQuatContractTests_NativeQuatContracts_0 FixtureInstance;
	FixtureInstance.DefaultExplicitAndZeroNormalizationUseNativeTolerance();
}
TEST_CASE("AngelscriptBind.Bindings.NativeQuatContracts.AngularDistanceTreatsQuaternionSignsAsTheSameRotation", "[Bindings][NativeQuatContracts]")
{
	FBindFixture_RuntimeNativeQuatContractTests_NativeQuatContracts_0 FixtureInstance;
	FixtureInstance.AngularDistanceTreatsQuaternionSignsAsTheSameRotation();
}
TEST_CASE("AngelscriptBind.Bindings.NativeQuatContracts.ScalarAndComponentCompoundOperatorsPreserveValues", "[Bindings][NativeQuatContracts]")
{
	FBindFixture_RuntimeNativeQuatContractTests_NativeQuatContracts_0 FixtureInstance;
	FixtureInstance.ScalarAndComponentCompoundOperatorsPreserveValues();
}
TEST_CASE("AngelscriptBind.Bindings.NativeQuatContracts.AxisAngleOutOverloadsWriteFloat32AndFloat64", "[Bindings][NativeQuatContracts]")
{
	FBindFixture_RuntimeNativeQuatContractTests_NativeQuatContracts_0 FixtureInstance;
	FixtureInstance.AxisAngleOutOverloadsWriteFloat32AndFloat64();
}
TEST_CASE("AngelscriptBind.Bindings.NativeQuatContracts.RotatorAndFloatQuaternionConversionsUseTheirNativeLayouts", "[Bindings][NativeQuatContracts]")
{
	FBindFixture_RuntimeNativeQuatContractTests_NativeQuatContracts_0 FixtureInstance;
	FixtureInstance.RotatorAndFloatQuaternionConversionsUseTheirNativeLayouts();
}
TEST_CASE("AngelscriptBind.Bindings.NativeQuatContracts.FullInterpolationHelpersPreserveNormalizedMidpoint", "[Bindings][NativeQuatContracts]")
{
	FBindFixture_RuntimeNativeQuatContractTests_NativeQuatContracts_0 FixtureInstance;
	FixtureInstance.FullInterpolationHelpersPreserveNormalizedMidpoint();
}
TEST_CASE("AngelscriptBind.Bindings.NativeQuatContracts.DirectionAndStringMethodsUseTheOwningQuaternion", "[Bindings][NativeQuatContracts]")
{
	FBindFixture_RuntimeNativeQuatContractTests_NativeQuatContracts_0 FixtureInstance;
	FixtureInstance.DirectionAndStringMethodsUseTheOwningQuaternion();
}
TEST_CASE("AngelscriptBind.Bindings.NativeQuatContracts.LogExpAndShortestArcRetainRotationAndSign", "[Bindings][NativeQuatContracts]")
{
	FBindFixture_RuntimeNativeQuatContractTests_NativeQuatContracts_0 FixtureInstance;
	FixtureInstance.LogExpAndShortestArcRetainRotationAndSign();
}

#endif
