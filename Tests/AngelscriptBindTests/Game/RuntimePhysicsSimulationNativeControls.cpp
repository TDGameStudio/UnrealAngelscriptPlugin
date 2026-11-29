#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimeScriptClassCoverageUtils.h"
#include "Components/SphereComponent.h"
#include "GameFramework/Actor.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace PhysicsSimulationControlPrivate
{
struct FBindFixture_RuntimePhysicsSimulationNativeControls_NativePhysicsSimulationContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using NativePhysicsSimulationContracts = FBindFixture_RuntimePhysicsSimulationNativeControls_NativePhysicsSimulationContracts_0;

    void ScriptDampingCenterAndImpulseMatchNativeComponent()
    {
        ScriptClassCoverageUtils::FCurrentScriptClassRuntime Fixture(*TestRunner);
        auto* Engine=Fixture.Start();ASSERT_THAT(IsNotNull(Engine));if(!Engine)return;
        FAngelscriptEngineScope Scope(*Engine);
        const FString Source=TEXT(R"AS(
UCLASS()
class UPhysicsSimulationNativeProbe : UObject
{
    UFUNCTION()
    int Run(UPrimitiveComponent Component)
    {
        Component.SetLinearDamping(0.5f);
        Component.SetAngularDamping(0.3f);
        Component.SetCenterOfMass(FVector(1.0f,2.0f,3.0f),NAME_None);
        Component.AddTorqueInDegrees(FVector(0.0f,0.0f,90.0f),NAME_None,true);
        Component.AddAngularImpulseInDegrees(FVector(0.0f,30.0f,45.0f),NAME_None,true);
        FVector Origin=Component.GetWorldLocation()+FVector(-25.0f,0.0f,0.0f);
        Component.AddRadialForce(Origin,100.0f,200.0f,ERadialImpulseFalloff::RIF_Constant,true);
        Component.AddRadialImpulse(Origin,100.0f,50.0f,ERadialImpulseFalloff::RIF_Linear,true);
        return Component.GetLinearDamping()>0.49f&&Component.GetAngularDamping()>0.29f?42:0;
    }
}
)AS");
        UClass* Class=ScriptClassCoverageUtils::AngelscriptFunctionalTestUtils::CompileScriptModule(
            *TestRunner,Fixture,TEXT("PhysicsSimulationNativeProbe"),TEXT("PhysicsSimulationNativeProbe.as"),Source,TEXT("UPhysicsSimulationNativeProbe"));
        ASSERT_THAT(IsNotNull(Class));if(!Class)return;
        FActorTestSpawner Spawner;Spawner.InitializeGameSubsystems();
        const auto MakeBody=[&](FVector Location)->USphereComponent*
        {
            AActor* Actor=Spawner.GetWorld().SpawnActor<AActor>();if(!Actor)return nullptr;
            auto* Sphere=NewObject<USphereComponent>(Actor);Actor->SetRootComponent(Sphere);
            Sphere->InitSphereRadius(30.0f);Sphere->SetWorldLocation(Location);
            Sphere->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
            Sphere->SetCollisionResponseToAllChannels(ECR_Ignore);Sphere->RegisterComponent();
            Sphere->SetEnableGravity(false);Sphere->SetSimulatePhysics(true);return Sphere;
        };
        auto* Script=MakeBody(FVector(0,0,100));auto* Native=MakeBody(FVector(1000,0,100));
        ASSERT_THAT(IsNotNull(Script));ASSERT_THAT(IsNotNull(Native));if(!Script||!Native)return;
        ASSERT_THAT(IsTrue(Script->IsSimulatingPhysics()&&Native->IsSimulatingPhysics()));
        Spawner.GetWorld().BeginPlay();
        ++GFrameCounter;Spawner.GetWorld().Tick(LEVELTICK_All,0.02f);
        TStrongObjectPtr<UObject> Probe(NewObject<UObject>(GetTransientPackage(),Class));
        auto* Function=Probe->FindFunction(TEXT("Run"));ASSERT_THAT(IsNotNull(Function));if(!Function)return;
        auto* Input=FindFProperty<FObjectPropertyBase>(Function,TEXT("Component"));
        auto* Return=CastField<FIntProperty>(Function->GetReturnProperty());
        ASSERT_THAT(IsNotNull(Input));ASSERT_THAT(IsNotNull(Return));if(!Input||!Return)return;
        FStructOnScope Parameters(Function);Input->SetObjectPropertyValue_InContainer(Parameters.GetStructMemory(),Script);
        Probe->ProcessEvent(Function,Parameters.GetStructMemory());
        ASSERT_THAT(AreEqual(42,Return->GetPropertyValue_InContainer(Parameters.GetStructMemory())));
        Native->SetLinearDamping(0.5f);Native->SetAngularDamping(0.3f);Native->SetCenterOfMass(FVector(1,2,3));
        Native->AddTorqueInDegrees(FVector(0,0,90),NAME_None,true);
        Native->AddAngularImpulseInDegrees(FVector(0,30,45),NAME_None,true);
        const FVector Origin=Native->GetComponentLocation()+FVector(-25,0,0);
        Native->AddRadialForce(Origin,100.0f,200.0f,RIF_Constant,true);
        Native->AddRadialImpulse(Origin,100.0f,50.0f,RIF_Linear,true);
        ++GFrameCounter;Spawner.GetWorld().Tick(LEVELTICK_All,0.02f);
        TestRunner->AddInfo(FString::Printf(TEXT("PhysicsNativeObserved: scriptLinear=%s;nativeLinear=%s;scriptAngular=%s;nativeAngular=%s"),
            *Script->GetPhysicsLinearVelocity().ToString(),*Native->GetPhysicsLinearVelocity().ToString(),
            *Script->GetPhysicsAngularVelocityInDegrees().ToString(),*Native->GetPhysicsAngularVelocityInDegrees().ToString()));
        ASSERT_THAT(IsNear(Native->GetLinearDamping(),Script->GetLinearDamping(),0.000001f));
        ASSERT_THAT(IsNear(Native->GetAngularDamping(),Script->GetAngularDamping(),0.000001f));
        ASSERT_THAT(IsTrue(Script->BodyInstance.COMNudge.Equals(Native->BodyInstance.COMNudge,0.000001)));
        ASSERT_THAT(IsTrue(Script->BodyInstance.COMNudge.Equals(FVector(1,2,3),0.000001)));
        ASSERT_THAT(IsTrue(Script->GetPhysicsLinearVelocity().Equals(Native->GetPhysicsLinearVelocity(),0.0001)));
        ASSERT_THAT(IsTrue(Script->GetPhysicsAngularVelocityInDegrees().Equals(Native->GetPhysicsAngularVelocityInDegrees(),0.0001)));
        ASSERT_THAT(IsTrue(Script->GetPhysicsLinearVelocity().Size()>1.0));
        ASSERT_THAT(IsTrue(Script->GetPhysicsAngularVelocityInDegrees().Size()>1.0));
        TestRunner->AddInfo(TEXT("PhysicsNativeOracle: liveBodies=2;ProcessEvent42=1;damping=1;COM=1;radialImpulseVelocity=1;angularImpulseVelocity=1;nativeMatches=1"));
    }
};

TEST_CASE("AngelscriptBind.Game.NativePhysicsSimulationContracts.ScriptDampingCenterAndImpulseMatchNativeComponent", "[Game][NativePhysicsSimulationContracts]")
{
	FBindFixture_RuntimePhysicsSimulationNativeControls_NativePhysicsSimulationContracts_0 FixtureInstance;
	FixtureInstance.ScriptDampingCenterAndImpulseMatchNativeComponent();
}

}
#endif
