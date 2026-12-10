#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeNativeMatrixContractTests_NativeMatrixContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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
        FScopedAngelscriptModule Module(*TestRunner,TEXT("ASNativeMatrixContract"),Source);
        ASSERT_THAT(IsTrue(Module.IsValid())); if(!Module.IsValid())return;
        ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner,Module.GetModule(),TEXT("int Run()"),TEXT("Native matrix contract"),1)));
    }
    void PositionAndDirectionTransformsPreserveHomogeneousW()
    { ExpectRun(TEXT("int Run() { FMatrix Matrix=FMatrix::Identity(); Matrix.SetOrigin(FVector(10.0,20.0,30.0)); FVector4 Position=Matrix.TransformPosition(FVector(1.0,2.0,3.0)); FVector4 Direction=Matrix.TransformVector(FVector(1.0,2.0,3.0)); return Position==FVector4(11.0,22.0,33.0,1.0) && Direction==FVector4(1.0,2.0,3.0,0.0)?1:0; }")); }
    void ScaledTranslationAndBothInversePathsRoundTripNativeVectors()
    { ExpectRun(TEXT("int Run() { FMatrix Matrix=FMatrix::Identity(); Matrix.SetAxis(0,FVector(2.0,0.0,0.0)); Matrix.SetAxis(1,FVector(0.0,3.0,0.0)); Matrix.SetAxis(2,FVector(0.0,0.0,4.0)); Matrix.SetOrigin(FVector(5.0,6.0,7.0)); FVector Original(1.0,2.0,3.0); FVector4 Transformed=Matrix.TransformPosition(Original); FVector Position(Transformed.X,Transformed.Y,Transformed.Z); FMatrix Inverse=Matrix.Inverse(); FMatrix Fast=Matrix.InverseFast(); FVector4 Back=Inverse.TransformPosition(Position); return Matrix.InverseTransformPosition(Position).Equals(Original,0.00001) && Matrix.InverseTransformVector(FVector(2.0,6.0,12.0)).Equals(Original,0.00001) && FVector(Back.X,Back.Y,Back.Z).Equals(Original,0.00001) && Fast==Inverse && Matrix.Determinant()==24.0 && Matrix.RotDeterminant()==24.0 && Matrix.GetMaximumAxisScale()==4.0 && Matrix.GetMinimumAxisScale()==2.0?1:0; }")); }
    void ScaledAndUnitAxisOutputsWriteThreeIndependentReferences()
    { ExpectRun(TEXT("int Run() { FMatrix Matrix=FMatrix::Identity(); Matrix.SetAxis(0,FVector(2.0,0.0,0.0)); Matrix.SetAxis(1,FVector(0.0,3.0,0.0)); Matrix.SetAxis(2,FVector(0.0,0.0,4.0)); FVector X; FVector Y; FVector Z; Matrix.GetScaledAxes(X,Y,Z); if(X!=FVector(2.0,0.0,0.0) || Y!=FVector(0.0,3.0,0.0) || Z!=FVector(0.0,0.0,4.0)) return -1; Matrix.GetUnitAxes(X,Y,Z); return X==FVector(1.0,0.0,0.0) && Y==FVector(0.0,1.0,0.0) && Z==FVector(0.0,0.0,1.0)?1:0; }")); }
    void ColumnMutationAndDoubleTransposeUseTheNativeMatrixLayout()
    { ExpectRun(TEXT("int Run() { FMatrix Matrix=FMatrix::Identity(); Matrix.SetColumn(0,FVector(2.0,3.0,4.0)); FMatrix Transposed=Matrix.GetTransposed(); FVector4 Axis=Transposed.TransformVector(FVector(1.0,0.0,0.0)); return Axis==FVector4(2.0,3.0,4.0,0.0) && Transposed.GetTransposed()==Matrix && !Matrix.ContainsNaN()?1:0; }")); }
    void MatrixMultiplicationOrderAndScalarResultsMatchNativeRowVectors()
    { ExpectRun(TEXT("int Run() { FMatrix Scale=FMatrix::Identity(); Scale.SetAxis(0,FVector(2.0,0.0,0.0)); FMatrix Translate=FMatrix::Identity(); Translate.SetOrigin(FVector(5.0,0.0,0.0)); FVector4 First=(Scale*Translate).TransformPosition(FVector(1.0,0.0,0.0)); FVector4 Second=(Translate*Scale).TransformPosition(FVector(1.0,0.0,0.0)); FMatrix Weighted=Scale*0.5; FMatrix Sum=FMatrix::Zero()+Scale; return First.X==7.0 && Second.X==12.0 && Weighted.GetMaximumAxisScale()==1.0 && Sum==Scale?1:0; }")); }
    void FrustumOutputsRespectTheEngineReverseZConvention()
    { ExpectRun(TEXT("int Run() { FMatrix Matrix=FMatrix::Identity(); FPlane Near; FPlane Far; FPlane Left; FPlane Right; FPlane Top; FPlane Bottom; bool Valid=Matrix.GetFrustumNearPlane(Near) && Matrix.GetFrustumFarPlane(Far) && Matrix.GetFrustumLeftPlane(Left) && Matrix.GetFrustumRightPlane(Right) && Matrix.GetFrustumTopPlane(Top) && Matrix.GetFrustumBottomPlane(Bottom); return Valid && FMath::Abs(Near.PlaneDot(FVector(0.0,0.0,1.0)))<0.00001 && FMath::Abs(Far.PlaneDot(FVector(0.0,0.0,0.0)))<0.00001 && FMath::Abs(Left.PlaneDot(FVector(-1.0,0.0,0.0)))<0.00001 && FMath::Abs(Right.PlaneDot(FVector(1.0,0.0,0.0)))<0.00001 && FMath::Abs(Top.PlaneDot(FVector(0.0,1.0,0.0)))<0.00001 && FMath::Abs(Bottom.PlaneDot(FVector(0.0,-1.0,0.0)))<0.00001?1:0; }")); }
    void RotationConversionsPreserveTheNativeQuarterTurn()
    { ExpectRun(TEXT("int Run() { FMatrix Matrix=FMatrix::Identity(); Matrix.SetAxis(0,FVector(0.0,1.0,0.0)); Matrix.SetAxis(1,FVector(-1.0,0.0,0.0)); Matrix.SetAxis(2,FVector(0.0,0.0,1.0)); FQuat Quat=Matrix.ToQuat(); FRotator Rotator=Matrix.Rotator(); return Quat.RotateVector(FVector::ForwardVector).Equals(FVector::RightVector,0.00001) && FMath::Abs(Rotator.Yaw-90.0)<0.001?1:0; }")); }
    void ArraysAndFunctionReturnsPreserveIndependentLargeMatrixValues()
    { ExpectRun(TEXT("FMatrix Make(FVector Origin) { FMatrix Matrix=FMatrix::Identity(); Matrix.SetOrigin(Origin); return Matrix; } int Run() { TArray<FMatrix> Values; Values.Add(Make(FVector(3.0,4.0,5.0))); FMatrix Copy=Values[0]; Copy.SetOrigin(FVector(9.0)); FMatrix Match=Make(FVector(3.0,4.0,5.0)); return Values.Num()==1 && Values[0].GetOrigin()==FVector(3.0,4.0,5.0) && Copy.GetOrigin()==FVector(9.0) && Values.Contains(Match) && Match.ComputeHash()==Values[0].ComputeHash()?1:0; }")); }
};

TEST_CASE("AngelscriptBind.Bindings.NativeMatrixContracts.PositionAndDirectionTransformsPreserveHomogeneousW", "[Bindings][NativeMatrixContracts]")
{
	FBindFixture_RuntimeNativeMatrixContractTests_NativeMatrixContracts_0 FixtureInstance;
	FixtureInstance.PositionAndDirectionTransformsPreserveHomogeneousW();
}
TEST_CASE("AngelscriptBind.Bindings.NativeMatrixContracts.ScaledTranslationAndBothInversePathsRoundTripNativeVectors", "[Bindings][NativeMatrixContracts]")
{
	FBindFixture_RuntimeNativeMatrixContractTests_NativeMatrixContracts_0 FixtureInstance;
	FixtureInstance.ScaledTranslationAndBothInversePathsRoundTripNativeVectors();
}
TEST_CASE("AngelscriptBind.Bindings.NativeMatrixContracts.ScaledAndUnitAxisOutputsWriteThreeIndependentReferences", "[Bindings][NativeMatrixContracts]")
{
	FBindFixture_RuntimeNativeMatrixContractTests_NativeMatrixContracts_0 FixtureInstance;
	FixtureInstance.ScaledAndUnitAxisOutputsWriteThreeIndependentReferences();
}
TEST_CASE("AngelscriptBind.Bindings.NativeMatrixContracts.ColumnMutationAndDoubleTransposeUseTheNativeMatrixLayout", "[Bindings][NativeMatrixContracts]")
{
	FBindFixture_RuntimeNativeMatrixContractTests_NativeMatrixContracts_0 FixtureInstance;
	FixtureInstance.ColumnMutationAndDoubleTransposeUseTheNativeMatrixLayout();
}
TEST_CASE("AngelscriptBind.Bindings.NativeMatrixContracts.MatrixMultiplicationOrderAndScalarResultsMatchNativeRowVectors", "[Bindings][NativeMatrixContracts]")
{
	FBindFixture_RuntimeNativeMatrixContractTests_NativeMatrixContracts_0 FixtureInstance;
	FixtureInstance.MatrixMultiplicationOrderAndScalarResultsMatchNativeRowVectors();
}
TEST_CASE("AngelscriptBind.Bindings.NativeMatrixContracts.FrustumOutputsRespectTheEngineReverseZConvention", "[Bindings][NativeMatrixContracts]")
{
	FBindFixture_RuntimeNativeMatrixContractTests_NativeMatrixContracts_0 FixtureInstance;
	FixtureInstance.FrustumOutputsRespectTheEngineReverseZConvention();
}
TEST_CASE("AngelscriptBind.Bindings.NativeMatrixContracts.RotationConversionsPreserveTheNativeQuarterTurn", "[Bindings][NativeMatrixContracts]")
{
	FBindFixture_RuntimeNativeMatrixContractTests_NativeMatrixContracts_0 FixtureInstance;
	FixtureInstance.RotationConversionsPreserveTheNativeQuarterTurn();
}
TEST_CASE("AngelscriptBind.Bindings.NativeMatrixContracts.ArraysAndFunctionReturnsPreserveIndependentLargeMatrixValues", "[Bindings][NativeMatrixContracts]")
{
	FBindFixture_RuntimeNativeMatrixContractTests_NativeMatrixContracts_0 FixtureInstance;
	FixtureInstance.ArraysAndFunctionReturnsPreserveIndependentLargeMatrixValues();
}

#endif
