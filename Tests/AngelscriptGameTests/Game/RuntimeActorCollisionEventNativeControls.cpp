#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimeScriptClassCoverageUtils.h"
#include "GameFramework/Actor.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace PhysicsActorEventsControlPrivate
{
struct FBindFixture_RuntimeActorCollisionEventNativeControls_NativeActorCollisionEventContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using NativeActorCollisionEventContracts = FBindFixture_RuntimeActorCollisionEventNativeControls_NativeActorCollisionEventContracts_0;

    void SparseEventsDeduplicateUnbindAndKeepNativePayloads()
    {
        ScriptClassCoverageUtils::FCurrentScriptClassRuntime Fixture(*TestRunner);
        auto* Engine=Fixture.Start();ASSERT_THAT(IsNotNull(Engine));if(!Engine)return;
        FAngelscriptEngineScope Scope(*Engine);
        const FString Source=TEXT(R"AS(
UCLASS()
class UActorCollisionEventProbe : UObject
{
    UPROPERTY() AActor ExpectedSource;
    UPROPERTY() AActor ExpectedOther;
    UPROPERTY() int HitCount=0;
    UPROPERTY() int BeginCount=0;
    UPROPERTY() int EndCount=0;
    UPROPERTY() bool PayloadMatched=false;
    UFUNCTION() void Bind(AActor Source)
    {
        Source.OnActorHit.AddUFunction(this,FName("OnHit"));
        Source.OnActorBeginOverlap.AddUFunction(this,FName("OnBegin"));
        Source.OnActorEndOverlap.AddUFunction(this,FName("OnEnd"));
    }
    UFUNCTION() void Unbind(AActor Source)
    {
        Source.OnActorHit.Unbind(this,FName("OnHit"));
        Source.OnActorBeginOverlap.UnbindObject(this);
        Source.OnActorEndOverlap.Clear();
    }
    UFUNCTION() void OnHit(AActor SelfActor,AActor OtherActor,FVector Impulse,const FHitResult& Hit)
    {
        HitCount++;
        PayloadMatched=SelfActor==ExpectedSource&&OtherActor==ExpectedOther
            &&Impulse.Equals(FVector(1.0f,2.0f,3.0f),0.000001f)
            &&Hit.GetbBlockingHit()&&Hit.BoneName==FName("ActorCollisionProbeBone");
    }
    UFUNCTION() void OnBegin(AActor SelfActor,AActor OtherActor)
    {
        if(SelfActor==ExpectedSource&&OtherActor==ExpectedOther)BeginCount++;
    }
    UFUNCTION() void OnEnd(AActor SelfActor,AActor OtherActor)
    {
        if(SelfActor==ExpectedSource&&OtherActor==ExpectedOther)EndCount++;
    }
}
)AS");
        UClass* Class=ScriptClassCoverageUtils::AngelscriptFunctionalTestUtils::CompileScriptModule(
            *TestRunner,Fixture,TEXT("ActorCollisionEventProbe"),TEXT("ActorCollisionEventProbe.as"),Source,TEXT("UActorCollisionEventProbe"));
        ASSERT_THAT(IsNotNull(Class));if(!Class)return;
        TStrongObjectPtr<UObject> Probe(NewObject<UObject>(GetTransientPackage(),Class));
        FActorTestSpawner Spawner;Spawner.InitializeGameSubsystems();
        AActor* Native=Spawner.GetWorld().SpawnActor<AActor>();
        AActor* Other=Spawner.GetWorld().SpawnActor<AActor>();
        ASSERT_THAT(IsNotNull(Native));ASSERT_THAT(IsNotNull(Other));if(!Native||!Other)return;
        for(const auto& Input: {TPair<FName,UObject*>{TEXT("ExpectedSource"),Native},TPair<FName,UObject*>{TEXT("ExpectedOther"),Other}})
        {
            auto* Property=FindFProperty<FObjectPropertyBase>(Class,Input.Key);
            ASSERT_THAT(IsNotNull(Property));if(!Property)return;
            Property->SetObjectPropertyValue_InContainer(Probe.Get(),Input.Value);
        }
        const auto Invoke=[&](const TCHAR* Name)
        {
            auto* Function=Probe->FindFunction(Name);if(!TestRunner->TestNotNull(Name,Function))return false;
            auto* Input=FindFProperty<FObjectPropertyBase>(Function,TEXT("Source"));
            if(!TestRunner->TestNotNull(TEXT("Actual native Actor argument"),Input))return false;
            FStructOnScope Parameters(Function);Input->SetObjectPropertyValue_InContainer(Parameters.GetStructMemory(),Native);
            Probe->ProcessEvent(Function,Parameters.GetStructMemory());return true;
        };
        const auto Broadcast=[&]()
        {
            FHitResult Hit;Hit.bBlockingHit=true;Hit.BoneName=TEXT("ActorCollisionProbeBone");
            Native->OnActorHit.Broadcast(Native,Other,FVector(1,2,3),Hit);
            Native->OnActorBeginOverlap.Broadcast(Native,Other);
            Native->OnActorEndOverlap.Broadcast(Native,Other);
        };
        const auto CheckCounts=[&](int32 Expected)
        {
            bool Good=true;
            for(const TCHAR* Name:{TEXT("HitCount"),TEXT("BeginCount"),TEXT("EndCount")})
            {
                auto* Property=FindFProperty<FIntProperty>(Class,Name);
                Good&=TestRunner->TestNotNull(Name,Property);
                if(Property)Good&=TestRunner->TestEqual(Name,Property->GetPropertyValue_InContainer(Probe.Get()),Expected);
            }
            return Good;
        };
        ASSERT_THAT(IsTrue(Invoke(TEXT("Bind"))));ASSERT_THAT(IsTrue(Invoke(TEXT("Bind"))));
        ASSERT_THAT(IsTrue(Native->OnActorHit.IsBound()&&Native->OnActorBeginOverlap.IsBound()&&Native->OnActorEndOverlap.IsBound()));
        Broadcast();ASSERT_THAT(IsTrue(CheckCounts(1)));
        auto* Matched=FindFProperty<FBoolProperty>(Class,TEXT("PayloadMatched"));
        ASSERT_THAT(IsNotNull(Matched));if(!Matched)return;
        ASSERT_THAT(IsTrue(Matched->GetPropertyValue_InContainer(Probe.Get())));
        ASSERT_THAT(IsTrue(Invoke(TEXT("Unbind"))));
        ASSERT_THAT(IsFalse(Native->OnActorHit.IsBound()||Native->OnActorBeginOverlap.IsBound()||Native->OnActorEndOverlap.IsBound()));
        Broadcast();ASSERT_THAT(IsTrue(CheckCounts(1)));
        ASSERT_THAT(IsTrue(Invoke(TEXT("Bind"))));Broadcast();ASSERT_THAT(IsTrue(CheckCounts(2)));
        TestRunner->AddInfo(TEXT("NativeActorSparseEvents: duplicateBindOnce=1;hitPayload=1;actorPayload=1;unbind=1;unbindObject=1;clear=1;rebind=1"));
    }
};

TEST_CASE("AngelscriptBind.Game.NativeActorCollisionEventContracts.SparseEventsDeduplicateUnbindAndKeepNativePayloads", "[Game][NativeActorCollisionEventContracts]")
{
	FBindFixture_RuntimeActorCollisionEventNativeControls_NativeActorCollisionEventContracts_0 FixtureInstance;
	FixtureInstance.SparseEventsDeduplicateUnbindAndKeepNativePayloads();
}

}
#endif
