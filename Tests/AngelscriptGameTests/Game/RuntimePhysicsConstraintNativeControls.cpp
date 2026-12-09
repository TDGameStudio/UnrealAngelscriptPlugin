#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimeScriptClassCoverageUtils.h"
#include "Components/SphereComponent.h"
#include "PhysicsEngine/PhysicsConstraintComponent.h"
#include "GameFramework/Actor.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace PhysicsConstraintNativeControlPrivate
{
struct FBindFixture_RuntimePhysicsConstraintNativeControls_NativePhysicsConstraintContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using NativePhysicsConstraintContracts = FBindFixture_RuntimePhysicsConstraintNativeControls_NativePhysicsConstraintContracts_0;

    void OutParametersProfileAndBreakMatchNativeComponent()
    {
        ScriptClassCoverageUtils::FCurrentScriptClassRuntime Fixture(*TestRunner);
        auto* Engine=Fixture.Start();ASSERT_THAT(IsNotNull(Engine));if(!Engine)return;
        FAngelscriptEngineScope Scope(*Engine);
        const FString Source=TEXT(R"AS(
UCLASS()
class UPhysicsConstraintNativeProbe : UObject
{
    UFUNCTION()
    int Run(UPhysicsConstraintComponent Constraint,UPrimitiveComponent A,UPrimitiveComponent B)
    {
        Constraint.SetConstrainedComponents(A,FName("ConstraintBoneA"),B,FName("ConstraintBoneB"));
        UPrimitiveComponent OutA; UPrimitiveComponent OutB;
        FName BoneA=FName("BeforeA"); FName BoneB=FName("BeforeB");
        Constraint.GetConstrainedComponents(OutA,BoneA,OutB,BoneB);
        Constraint.SetLinearXLimit(ELinearConstraintMotion::LCM_Locked,0.0f);
        Constraint.SetLinearYLimit(ELinearConstraintMotion::LCM_Limited,25.0f);
        Constraint.SetLinearZLimit(ELinearConstraintMotion::LCM_Free,0.0f);
        Constraint.SetAngularSwing1Limit(EAngularConstraintMotion::ACM_Limited,45.0f);
        Constraint.SetAngularSwing2Limit(EAngularConstraintMotion::ACM_Locked,0.0f);
        Constraint.SetAngularTwistLimit(EAngularConstraintMotion::ACM_Free,0.0f);
        Constraint.SetLinearPositionDrive(true,false,true);
        Constraint.SetLinearPositionTarget(FVector(5.0f,0.0f,10.0f));
        Constraint.BreakConstraint();
        return OutA==A&&OutB==B&&BoneA==FName("ConstraintBoneA")&&BoneB==FName("ConstraintBoneB")?42:0;
    }
}
)AS");
        UClass* Class=ScriptClassCoverageUtils::AngelscriptFunctionalTestUtils::CompileScriptModule(
            *TestRunner,Fixture,TEXT("PhysicsConstraintNativeProbe"),TEXT("PhysicsConstraintNativeProbe.as"),Source,TEXT("UPhysicsConstraintNativeProbe"));
        ASSERT_THAT(IsNotNull(Class));if(!Class)return;
        FActorTestSpawner Spawner;Spawner.InitializeGameSubsystems();
        AActor* Owner=Spawner.GetWorld().SpawnActor<AActor>();ASSERT_THAT(IsNotNull(Owner));if(!Owner)return;
        auto* A=NewObject<USphereComponent>(Owner);auto* B=NewObject<USphereComponent>(Owner);
        auto* Script=NewObject<UPhysicsConstraintComponent>(Owner);auto* Native=NewObject<UPhysicsConstraintComponent>(Owner);
        ASSERT_THAT(IsNotNull(A));ASSERT_THAT(IsNotNull(B));ASSERT_THAT(IsNotNull(Script));ASSERT_THAT(IsNotNull(Native));
        if(!A||!B||!Script||!Native)return;
        TStrongObjectPtr<UObject> Probe(NewObject<UObject>(GetTransientPackage(),Class));
        auto* Function=Probe->FindFunction(TEXT("Run"));ASSERT_THAT(IsNotNull(Function));if(!Function)return;
        FStructOnScope Parameters(Function);
        const TPair<const TCHAR*,UObject*> Inputs[]={{TEXT("Constraint"),Script},{TEXT("A"),A},{TEXT("B"),B}};
        for(const auto& Input:Inputs)
        {
            auto* Property=FindFProperty<FObjectPropertyBase>(Function,Input.Key);
            ASSERT_THAT(IsNotNull(Property));if(!Property)return;
            ASSERT_THAT(IsTrue(Input.Value->IsA(Property->PropertyClass)));
            Property->SetObjectPropertyValue_InContainer(Parameters.GetStructMemory(),Input.Value);
        }
        Probe->ProcessEvent(Function,Parameters.GetStructMemory());
        auto* Return=CastField<FIntProperty>(Function->GetReturnProperty());ASSERT_THAT(IsNotNull(Return));if(!Return)return;
        ASSERT_THAT(AreEqual(42,Return->GetPropertyValue_InContainer(Parameters.GetStructMemory())));
        UPrimitiveComponent* OutA=nullptr;UPrimitiveComponent* OutB=nullptr;FName BoneA,BoneB;
        Script->GetConstrainedComponents(OutA,BoneA,OutB,BoneB);
        ASSERT_THAT(IsTrue(OutA==A&&OutB==B));
        ASSERT_THAT(AreEqual(FName(TEXT("ConstraintBoneA")),BoneA));ASSERT_THAT(AreEqual(FName(TEXT("ConstraintBoneB")),BoneB));
        Native->SetConstrainedComponents(A,TEXT("ConstraintBoneA"),B,TEXT("ConstraintBoneB"));
        Native->SetLinearXLimit(LCM_Locked,0);Native->SetLinearYLimit(LCM_Limited,25);Native->SetLinearZLimit(LCM_Free,0);
        Native->SetAngularSwing1Limit(ACM_Limited,45);Native->SetAngularSwing2Limit(ACM_Locked,0);Native->SetAngularTwistLimit(ACM_Free,0);
        Native->SetLinearPositionDrive(true,false,true);Native->SetLinearPositionTarget(FVector(5,0,10));Native->BreakConstraint();
        const auto& Actual=Script->ConstraintInstance;const auto& Expected=Native->ConstraintInstance;
        ASSERT_THAT(IsTrue(Actual.GetLinearXMotion()==Expected.GetLinearXMotion()));
        ASSERT_THAT(IsTrue(Actual.GetLinearYMotion()==Expected.GetLinearYMotion()));
        ASSERT_THAT(IsTrue(Actual.GetLinearZMotion()==Expected.GetLinearZMotion()));
        ASSERT_THAT(IsNear(Expected.GetLinearLimit(),Actual.GetLinearLimit(),0.000001f));
        ASSERT_THAT(IsTrue(Actual.GetAngularSwing1Motion()==Expected.GetAngularSwing1Motion()));
        ASSERT_THAT(IsTrue(Actual.GetAngularSwing2Motion()==Expected.GetAngularSwing2Motion()));
        ASSERT_THAT(IsTrue(Actual.GetAngularTwistMotion()==Expected.GetAngularTwistMotion()));
        ASSERT_THAT(IsNear(Expected.GetAngularSwing1Limit(),Actual.GetAngularSwing1Limit(),0.000001f));
        ASSERT_THAT(IsNear(45.0f,Actual.GetAngularSwing1Limit(),0.000001f));
        const auto& Drive=Actual.ProfileInstance.LinearDrive;
        ASSERT_THAT(IsTrue(Drive.XDrive.bEnablePositionDrive&&!Drive.YDrive.bEnablePositionDrive&&Drive.ZDrive.bEnablePositionDrive));
        ASSERT_THAT(IsTrue(Drive.PositionTarget.Equals(FVector(5,0,10),0.000001)));
        ASSERT_THAT(IsTrue(Script->IsBroken()&&Native->IsBroken()));
        TestRunner->AddInfo(TEXT("NativeConstraintOracle: outputObjects=1;outputNames=1;ProcessEvent42=1;nativeMotions=1;angle45=1;driveAxes=1;target=1;broken=1"));
    }
};

TEST_CASE("AngelscriptBind.Game.NativePhysicsConstraintContracts.OutParametersProfileAndBreakMatchNativeComponent", "[Game][NativePhysicsConstraintContracts]")
{
	FBindFixture_RuntimePhysicsConstraintNativeControls_NativePhysicsConstraintContracts_0 FixtureInstance;
	FixtureInstance.OutParametersProfileAndBreakMatchNativeComponent();
}

}
#endif
