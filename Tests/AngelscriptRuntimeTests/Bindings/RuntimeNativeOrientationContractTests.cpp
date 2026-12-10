#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "FunctionLibraries/AngelscriptMathLibrary.h"
#include "Math/RotationMatrix.h"
#if WITH_ANGELSCRIPT_TESTS
struct FBindFixture_RuntimeNativeOrientationContractTests_NativeOrientationContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    struct FProgram
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Fixture;
        asIScriptModule* Module=nullptr;
        explicit FProgram(FAutomationTestBase& Test):Fixture(Test)
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            const bool Ready=Fixture.Compile(TEXT("ASNativeOrientationContracts"),TEXT("ASNativeOrientationContracts.as"),TEXT(R"AS(
                FRotator Axes(FVector X,FVector Y,FVector Z){return FRotator::MakeFromAxes(X,Y,Z);}
                FRotator Compose(FRotator A,FRotator B){return A.Compose(B);}
                double Distance(FRotator A,FRotator B){return A.AngularDistance(B);}
                FVector Forward(FRotator R){return R.GetForwardVector();}
                FVector Right(FRotator R){return R.GetRightVector();}
                FVector Up(FRotator R){return R.GetUpVector();}
                FQuat QX(FVector X){return FQuat::MakeFromX(X);}
                FQuat QY(FVector Y){return FQuat::MakeFromY(Y);}
                FQuat QZ(FVector Z){return FQuat::MakeFromZ(Z);}
                FQuat QXY(FVector X,FVector Y){return FQuat::MakeFromXY(X,Y);}
                FQuat QXZ(FVector X,FVector Z){return FQuat::MakeFromXZ(X,Z);}
                FQuat QYX(FVector Y,FVector X){return FQuat::MakeFromYX(Y,X);}
                FQuat QYZ(FVector Y,FVector Z){return FQuat::MakeFromYZ(Y,Z);}
                FQuat QZX(FVector Z,FVector X){return FQuat::MakeFromZX(Z,X);}
                FQuat QZY(FVector Z,FVector Y){return FQuat::MakeFromZY(Z,Y);}
                FQuat QAxes(FVector X,FVector Y,FVector Z){return FQuat::MakeFromAxes(X,Y,Z);}
                FQuat QDelta(FQuat A,FQuat B){return FQuat::GetDelta(A,B);}
                FQuat QApplyDelta(FQuat A,FQuat B){return FQuat::ApplyDelta(A,B);}
                FQuat QRelative(FQuat A,FQuat B){return FQuat::GetRelative(A,B);}
                FQuat QApplyRelative(FQuat A,FQuat B){return FQuat::ApplyRelative(A,B);}
                FQuat Angular(FVector V,double Time){return FQuat::MakeDeltaRotationFromAngularVelocity(V,Time);}
                FVector Velocity(FQuat Q,double Time){return FQuat::MakeAngularVelocityFromDeltaRotation(Q,Time);}
                FTransform TDelta(FTransform A,FTransform B){return FTransform::GetDelta(A,B);}
                FTransform TApplyDelta(FTransform A,FTransform B){return FTransform::ApplyDelta(A,B);}
                FTransform TRelative(FTransform A,FTransform B){return FTransform::GetRelative(A,B);}
                FTransform TApplyRelative(FTransform A,FTransform B){return FTransform::ApplyRelative(A,B);}
                FTransform SetRotator(FTransform Value,FRotator Rotation){FTransform Result=Value;Result.SetRotation(Rotation);return Result;}
                FTransform SetQuat(FTransform Value,FQuat Rotation){FTransform Result=Value;Result.SetRotation(Rotation);return Result;}
            )AS"),Observation);
            if(!Test.TestTrue(TEXT("Native orientation program compiles through actual disk Runtime"),Ready))return;
            Module=Fixture.CompiledOwner->GetScriptEngine()->GetModule("ASNativeOrientationContracts");Test.TestNotNull(TEXT("Native orientation module published"),Module);
        }
    };
    template<typename TResult,typename... TArgs>TResult Invoke(FProgram& Program,const TCHAR* Declaration,TArgs&... Args)
    {
        TResult Result{};if(!Program.Module)return Result;
        AngelscriptBoundValueTest::FBoundValueVmInvoker Call(*TestRunner,*Program.Module,Declaration);
        (Call.AddArgStruct(Args),...);if(Call.IsValid())Call.ExecuteAndExtractStruct(Result);return Result;
    }
    template<typename TResult,typename TArg>TResult InvokeTime(FProgram& Program,const TCHAR* Declaration,TArg& Arg,double Time)
    {
        TResult Result{};if(!Program.Module)return Result;
        AngelscriptBoundValueTest::FBoundValueVmInvoker Call(*TestRunner,*Program.Module,Declaration);
        Call.AddArgStruct(Arg).AddArg(Time);if(Call.IsValid())Call.ExecuteAndExtractStruct(Result);return Result;
    }
    void CheckQuat(const FQuat& Actual,const FQuat& Expected)
    {
        ASSERT_THAT(IsFalse(Actual.ContainsNaN()));ASSERT_THAT(IsTrue(Actual.IsNormalized()));
        ASSERT_THAT(IsTrue(FMath::Abs(Actual.GetNormalized()|Expected.GetNormalized())>=1.0-1.e-10));
    }
    void CheckTransform(const FTransform& Actual,const FTransform& Expected)
    {
        CheckQuat(Actual.GetRotation(),Expected.GetRotation());
        ASSERT_THAT(IsTrue(Actual.GetTranslation().Equals(Expected.GetTranslation(),1.e-8)));
        ASSERT_THAT(IsTrue(Actual.GetScale3D().Equals(Expected.GetScale3D(),1.e-8)));
    }
public:
    void RotatorFactoryDirectionsCompositionAndDegreeDistanceMatchNativeNonCanonicalInputs()
    {
        FProgram Program(*TestRunner);ASSERT_THAT(IsNotNull(Program.Module));if(!Program.Module)return;
        const FRotator Rotation(17,-43,29);const FRotationMatrix Matrix(Rotation);
        FVector X=Matrix.GetUnitAxis(EAxis::X)*3,Y=Matrix.GetUnitAxis(EAxis::Y)*7,Z=Matrix.GetUnitAxis(EAxis::Z)*11;
        FRotator Actual=Invoke<FRotator>(Program,TEXT("FRotator Axes(FVector,FVector,FVector)"),X,Y,Z);
        const FRotator Expected=FMatrix(X.GetSafeNormal(),Y.GetSafeNormal(),Z.GetSafeNormal(),FVector::ZeroVector).Rotator();CheckQuat(Actual.Quaternion(),Expected.Quaternion());
        ASSERT_THAT(IsTrue(Invoke<FVector>(Program,TEXT("FVector Forward(FRotator)"),Actual).Equals(Expected.Vector(),1.e-10)));
        ASSERT_THAT(IsTrue(Invoke<FVector>(Program,TEXT("FVector Right(FRotator)"),Actual).Equals(FRotationMatrix(Expected).GetScaledAxis(EAxis::Y),1.e-10)));
        ASSERT_THAT(IsTrue(Invoke<FVector>(Program,TEXT("FVector Up(FRotator)"),Actual).Equals(FRotationMatrix(Expected).GetScaledAxis(EAxis::Z),1.e-10)));
        FRotator A(23,61,-17),B(-38,12,49);const FRotator Composed=Invoke<FRotator>(Program,TEXT("FRotator Compose(FRotator,FRotator)"),A,B);
        CheckQuat(Composed.Quaternion(),FQuat(B)*FQuat(A));ASSERT_THAT(IsTrue(FMath::Abs((FQuat(A)*FQuat(B))|(FQuat(B)*FQuat(A)))<0.99));
        AngelscriptBoundValueTest::FBoundValueVmInvoker Distance(*TestRunner,*Program.Module,TEXT("double Distance(FRotator,FRotator)"));Distance.AddArgStruct(A).AddArgStruct(B);
        ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Distance.CallAndReturn<double>(-1),FMath::RadiansToDegrees(FQuat(A).AngularDistance(FQuat(B))),1.e-10)));
    }
    void AllQuaternionAxisFactoriesMatchNativeMatricesForScaledRotatedAxes()
    {
        FProgram Program(*TestRunner);ASSERT_THAT(IsNotNull(Program.Module));if(!Program.Module)return;
        const FRotationMatrix Basis(FRotator(-21,73,14));FVector X=Basis.GetUnitAxis(EAxis::X)*2,Y=Basis.GetUnitAxis(EAxis::Y)*5,Z=Basis.GetUnitAxis(EAxis::Z)*9;
        CheckQuat(Invoke<FQuat>(Program,TEXT("FQuat QX(FVector)"),X),FRotationMatrix::MakeFromX(X).ToQuat());
        CheckQuat(Invoke<FQuat>(Program,TEXT("FQuat QY(FVector)"),Y),FRotationMatrix::MakeFromY(Y).ToQuat());
        CheckQuat(Invoke<FQuat>(Program,TEXT("FQuat QZ(FVector)"),Z),FRotationMatrix::MakeFromZ(Z).ToQuat());
        CheckQuat(Invoke<FQuat>(Program,TEXT("FQuat QXY(FVector,FVector)"),X,Y),FRotationMatrix::MakeFromXY(X,Y).ToQuat());
        CheckQuat(Invoke<FQuat>(Program,TEXT("FQuat QXZ(FVector,FVector)"),X,Z),FRotationMatrix::MakeFromXZ(X,Z).ToQuat());
        CheckQuat(Invoke<FQuat>(Program,TEXT("FQuat QYX(FVector,FVector)"),Y,X),FRotationMatrix::MakeFromYX(Y,X).ToQuat());
        CheckQuat(Invoke<FQuat>(Program,TEXT("FQuat QYZ(FVector,FVector)"),Y,Z),FRotationMatrix::MakeFromYZ(Y,Z).ToQuat());
        CheckQuat(Invoke<FQuat>(Program,TEXT("FQuat QZX(FVector,FVector)"),Z,X),FRotationMatrix::MakeFromZX(Z,X).ToQuat());
        CheckQuat(Invoke<FQuat>(Program,TEXT("FQuat QZY(FVector,FVector)"),Z,Y),FRotationMatrix::MakeFromZY(Z,Y).ToQuat());
        CheckQuat(Invoke<FQuat>(Program,TEXT("FQuat QAxes(FVector,FVector,FVector)"),X,Y,Z),FMatrix(X.GetSafeNormal(),Y.GetSafeNormal(),Z.GetSafeNormal(),FVector::ZeroVector).ToQuat());
    }
    void QuaternionDeltaRelativeOrderAndAngularTimeBoundariesMatchNativeLibrary()
    {
        FProgram Program(*TestRunner);ASSERT_THAT(IsNotNull(Program.Module));if(!Program.Module)return;
        FQuat A(FRotator(23,61,-17)),B(FRotator(-38,12,49));
        CheckQuat(Invoke<FQuat>(Program,TEXT("FQuat QDelta(FQuat,FQuat)"),A,B),B*A.Inverse());
        CheckQuat(Invoke<FQuat>(Program,TEXT("FQuat QApplyDelta(FQuat,FQuat)"),A,B),B*A);
        CheckQuat(Invoke<FQuat>(Program,TEXT("FQuat QRelative(FQuat,FQuat)"),A,B),A.Inverse()*B);
        CheckQuat(Invoke<FQuat>(Program,TEXT("FQuat QApplyRelative(FQuat,FQuat)"),A,B),A*B);
        const float Times[]={-0.5f,0.f,KINDA_SMALL_NUMBER*0.5f,KINDA_SMALL_NUMBER,0.25f};
        for(const FVector& Value:{FVector::ZeroVector,FVector(1.e-7,0,0),FVector(1,2,-3)})
        {
            FVector Velocity=Value;
            for(float Time:Times)
            {
                FQuat Delta=InvokeTime<FQuat>(Program,TEXT("FQuat Angular(FVector,double)"),Velocity,double(Time));
                CheckQuat(Delta,UAngelscriptFQuatStaticLibrary::MakeDeltaRotationFromAngularVelocity(Velocity,Time));
                FVector Actual=InvokeTime<FVector>(Program,TEXT("FVector Velocity(FQuat,double)"),Delta,double(Time));
                FVector Expected=UAngelscriptFQuatStaticLibrary::MakeAngularVelocityFromDeltaRotation(Delta,Time);
                ASSERT_THAT(IsTrue(Actual.Equals(Expected,1.e-7)));
            }
        }
    }
    void TransformDeltaRelativeAndRotationOverloadsKeepNativeOrderTranslationAndScale()
    {
        FProgram Program(*TestRunner);ASSERT_THAT(IsNotNull(Program.Module));if(!Program.Module)return;
        FTransform A(FRotator(17,-43,29),FVector(13,-8,5),FVector(2,3,4)),B(FRotator(-21,73,14),FVector(-7,19,11),FVector(5,2,3));
        CheckTransform(Invoke<FTransform>(Program,TEXT("FTransform TDelta(FTransform,FTransform)"),A,B),A.Inverse()*B);
        CheckTransform(Invoke<FTransform>(Program,TEXT("FTransform TApplyDelta(FTransform,FTransform)"),A,B),A*B);
        CheckTransform(Invoke<FTransform>(Program,TEXT("FTransform TRelative(FTransform,FTransform)"),A,B),B.GetRelativeTransform(A));
        CheckTransform(Invoke<FTransform>(Program,TEXT("FTransform TApplyRelative(FTransform,FTransform)"),A,B),B*A);
        FRotator Rotation(-31,67,22);FQuat Quat(Rotation);FTransform Expected=A;Expected.SetRotation(Quat);
        CheckTransform(Invoke<FTransform>(Program,TEXT("FTransform SetRotator(FTransform,FRotator)"),A,Rotation),Expected);
        CheckTransform(Invoke<FTransform>(Program,TEXT("FTransform SetQuat(FTransform,FQuat)"),A,Quat),Expected);
    }
};

TEST_CASE("AngelscriptBind.Bindings.NativeOrientationContracts.RotatorFactoryDirectionsCompositionAndDegreeDistanceMatchNativeNonCanonicalInputs", "[Bindings][NativeOrientationContracts]")
{
	FBindFixture_RuntimeNativeOrientationContractTests_NativeOrientationContracts_0 FixtureInstance;
	FixtureInstance.RotatorFactoryDirectionsCompositionAndDegreeDistanceMatchNativeNonCanonicalInputs();
}
TEST_CASE("AngelscriptBind.Bindings.NativeOrientationContracts.AllQuaternionAxisFactoriesMatchNativeMatricesForScaledRotatedAxes", "[Bindings][NativeOrientationContracts]")
{
	FBindFixture_RuntimeNativeOrientationContractTests_NativeOrientationContracts_0 FixtureInstance;
	FixtureInstance.AllQuaternionAxisFactoriesMatchNativeMatricesForScaledRotatedAxes();
}
TEST_CASE("AngelscriptBind.Bindings.NativeOrientationContracts.QuaternionDeltaRelativeOrderAndAngularTimeBoundariesMatchNativeLibrary", "[Bindings][NativeOrientationContracts]")
{
	FBindFixture_RuntimeNativeOrientationContractTests_NativeOrientationContracts_0 FixtureInstance;
	FixtureInstance.QuaternionDeltaRelativeOrderAndAngularTimeBoundariesMatchNativeLibrary();
}
TEST_CASE("AngelscriptBind.Bindings.NativeOrientationContracts.TransformDeltaRelativeAndRotationOverloadsKeepNativeOrderTranslationAndScale", "[Bindings][NativeOrientationContracts]")
{
	FBindFixture_RuntimeNativeOrientationContractTests_NativeOrientationContracts_0 FixtureInstance;
	FixtureInstance.TransformDeltaRelativeAndRotationOverloadsKeepNativeOrderTranslationAndScale();
}

#endif
