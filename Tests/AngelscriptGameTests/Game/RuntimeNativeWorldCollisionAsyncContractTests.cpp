#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimePreprocessorTestUtils.h"
#include "Bindings/RuntimeBoundValueTestInvokers.h"
#include "ClassGenerator/ASFunction.h"
#include "Components/ActorComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "FunctionLibraries/WorldCollisionStatics.h"
#include "CollisionQueryParams.h"
#include "UObject/UnrealType.h"
#include "as_scriptfunction.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
namespace WorldCollisionAsyncNativeHelpers
{
    struct FAsyncCollisionRuntime
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        FAngelscriptEngine Runtime;
        FAngelscriptEngine* Owner(){return Runtime.IsReady()?FAngelscriptEngine::TryGetByScriptEngine(Runtime.GetScriptEngine()):nullptr;}
    };
    UClass* CompileScriptModule(FAutomationTestBase& Test,FAsyncCollisionRuntime& Program,FName,const FString& Filename,const FString& Source,FName ClassName)
    {
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/world-collision-async")/Program.Id);
        if(!Test.TestTrue(TEXT("Write exact original async collision disk program"),IFileManager::Get().MakeDirectory(*Root,true)&&FFileHelper::SaveStringToFile(Source,*(Root/Filename))))return nullptr;
        FAngelscriptEngineStartupRequest Request{true,true};Request.SourceRoots.Add(Root);Request.ScriptPackageName=TEXT("/Script/ASWorldCollisionAsync_")+Program.Id;Program.Runtime.Start(Request);
        if(!Test.TestTrue(*Program.Runtime.GetDiagnostic(),Program.Runtime.IsReady()))return nullptr;
        UClass* Class=Program.Runtime.FindScriptClass(ClassName.ToString());Test.TestNotNull(TEXT("Original async script actor class published by new Runtime"),Class);return Class;
    }
    AActor* SpawnScriptActor(FAutomationTestBase& Test,FActorTestSpawner& Spawner,UClass* Class)
    {return Test.TestNotNull(TEXT("Original async actor class available for native spawn"),Class)?&Spawner.SpawnActorAt<AActor>(FVector::ZeroVector,FRotator::ZeroRotator,FActorSpawnParameters(),Class):nullptr;}
    void BeginPlayActor(FAsyncCollisionRuntime& Program,AActor& Actor)
    {FAngelscriptEngineScope Scope(*Program.Owner(),&Actor);if(!Actor.HasActorBegunPlay())Actor.DispatchBeginPlay();}
    void TickWorld(FAsyncCollisionRuntime& Program,UWorld& World,float Delta,int32 Count)
    {
        for(int32 Index=0;Index<Count;++Index)
        {
            ++GFrameCounter;FAngelscriptEngineScope Scope(*Program.Owner(),&World);World.Tick(LEVELTICK_All,Delta);
            // Preserve the retained standalone-spawner helper's explicit actor/component dispatch.
            for(TActorIterator<AActor> It(&World);It;++It)
            {
                if(AActor* Actor=*It)
                {
                    FAngelscriptEngineScope ActorScope(*Program.Owner(),Actor);Actor->Tick(Delta);TArray<UActorComponent*> Components;Actor->GetComponents(Components);
                    for(UActorComponent* Component:Components)if(Component && Component->IsRegistered() && Component->IsComponentTickEnabled())
                    {FAngelscriptEngineScope ComponentScope(*Program.Owner(),Component);Component->TickComponent(Delta,LEVELTICK_All,&Component->PrimaryComponentTick);}
                }
            }
        }
    }
    UFunction* FindGeneratedFunction(UClass* Class,FName Name){return Class?Class->FindFunctionByName(Name):nullptr;}
    bool ExecuteGeneratedIntEventOnGameThread(UObject* Object,UFunction* Function,int32& Result)
    {
        if(!IsInGameThread() || !Object || !Function || Function->NumParms!=1 || !CastField<FIntProperty>(Function->GetReturnProperty()))return false;
        auto* Owner=FAngelscriptEngine::TryGetCurrentEngine();if(!Owner)return false;FAngelscriptEngineScope Scope(*Owner,Object);
        if(auto* Script=Cast<UASFunction>(Function))Script->RuntimeCallEvent(Object,&Result);else Object->ProcessEvent(Function,&Result);return true;
    }
    bool ReadIntPropertyChecked(FAutomationTestBase& Test,UObject* Object,FName Name,int32& Result)
    {auto* Property=Object?FindFProperty<FIntProperty>(Object->GetClass(),Name):nullptr;if(!Test.TestNotNull(*Name.ToString(),Property))return false;Result=Property->GetPropertyValue_InContainer(Object);return true;}
}
using namespace WorldCollisionAsyncNativeHelpers;


namespace
{
    const TCHAR* AsyncProbeSource=TEXT(R"AS(int DeliveredTotal=0;
int ReadDeliveredTotal(){return DeliveredTotal;}
int HandleAlias(FTraceHandle& H){H._FrameNumber=uint32(0x80000001);H._Index=uint32(0xf1234567);return 1;}
void BindTraceGood(FScriptTraceDelegate& D,UObject O){D.BindUFunction(O,FName("OnLine"));}
void BindTraceBad(FScriptTraceDelegate& D,UObject O){D.BindUFunction(O,FName("Bad"));}
void BindTraceMissing(FScriptTraceDelegate& D,UObject O){D.BindUFunction(O,FName("Missing"));}
void BindOverlapBad(FScriptOverlapDelegate& D,UObject O){D.BindUFunction(O,FName("OnLine"));}
UCLASS() class ANativeAsyncCollisionProbe:AActor
{
    UPROPERTY() int LineCount=0;
    UPROPERTY() int OverlapCount=0;
    UPROPERTY() uint32 LastLineUser=0;
    UPROPERTY() uint32 LastOverlapUser=0;
    UPROPERTY() uint64 LastLineHandle=0;
    UPROPERTY() uint64 LastOverlapHandle=0;
    UPROPERTY() uint64 SubmittedLineHandle=0;
    UPROPERTY() uint64 SubmittedOverlapHandle=0;
    UPROPERTY() TArray<FHitResult> SavedHits;
    UPROPERTY() TArray<FOverlapResult> SavedOverlaps;
    UFUNCTION() void Bad(int Value){}
    UFUNCTION() void OnLine(uint64 Handle,const TArray<FHitResult>& Results,uint32 UserData)
    {++DeliveredTotal;++LineCount;LastLineUser=UserData;LastLineHandle=Handle;SavedHits=Results;}
    UFUNCTION() void OnOverlap(uint64 Handle,const TArray<FOverlapResult>& Results,uint32 UserData)
    {++DeliveredTotal;++OverlapCount;LastOverlapUser=UserData;LastOverlapHandle=Handle;SavedOverlaps=Results;}
    UFUNCTION() int Start()
    {
        UWorld World = GetWorld();
        FScriptTraceDelegate L;L.BindUFunction(this,FName("OnLine"));
        FTraceHandle LH=World.AsyncLineTraceByChannel(EAsyncTraceType::Single,FVector(-200,0,0),FVector(200,0,0),ECollisionChannel::ECC_Visibility,FCollisionQueryParams::DefaultQueryParam,FCollisionResponseParams::DefaultResponseParam,L,uint32(0x80000001));
        SubmittedLineHandle=LH._Handle;
        FScriptOverlapDelegate O;O.BindUFunction(this,FName("OnOverlap"));
        FTraceHandle OH=World.AsyncOverlapByChannel(FVector::ZeroVector,FQuat::Identity,ECollisionChannel::ECC_Visibility,FCollisionShape::MakeBox(FVector(30,30,30)),FCollisionQueryParams::DefaultQueryParam,FCollisionResponseParams::DefaultResponseParam,O,uint32(0xf1234567));
        SubmittedOverlapHandle=OH._Handle;
        return World.IsTraceHandleValid(LH,false)&&World.IsTraceHandleValid(OH,true)?1:0;
    }
}
)AS");
}
struct FBindFixture_RuntimeNativeWorldCollisionAsyncContractTests_NativeWorldCollisionAsyncContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using NativeWorldCollisionAsyncContracts = FBindFixture_RuntimeNativeWorldCollisionAsyncContractTests_NativeWorldCollisionAsyncContracts_0;

    struct FFixture
    {
        FAsyncCollisionRuntime Program;
        FActorTestSpawner Spawner;
        UClass* Class=nullptr;AActor* Receiver=nullptr;AActor* Target=nullptr;UBoxComponent* Box=nullptr;
        bool Create(FAutomationTestBase& Test)
        {
            Class=CompileScriptModule(Test,Program,TEXT("NativeAsyncCollisionProbe"),TEXT("NativeAsyncCollisionProbe.as"),AsyncProbeSource,TEXT("ANativeAsyncCollisionProbe"));if(!Class)return false;
            Spawner.InitializeGameSubsystems();Target=&Spawner.SpawnActor<AActor>();
            Box=NewObject<UBoxComponent>(Target);if(!Test.TestNotNull(TEXT("Native async target box"),Box))return false;Target->AddInstanceComponent(Box);Target->SetRootComponent(Box);Box->RegisterComponent();Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Box->SetCollisionObjectType(ECC_WorldDynamic);Box->SetCollisionResponseToAllChannels(ECR_Block);Box->SetGenerateOverlapEvents(true);Box->SetBoxExtent(FVector(50,50,50));Box->SetWorldLocation(FVector::ZeroVector);
            Receiver=SpawnScriptActor(Test,Spawner,Class);if(!Receiver)return false;BeginPlayActor(Program,*Receiver);return true;
        }
        UWorld& World(){return *Target->GetWorld();}
        asIScriptModule& Module(){return *Program.Runtime.GetScriptEngine()->GetModule("NativeAsyncCollisionProbe");}
        int32 Read(const TCHAR* Name){auto* P=FindFProperty<FIntProperty>(Class,Name);check(P);return P->GetPropertyValue_InContainer(Receiver);}
        template<typename P,typename T>T Value(const TCHAR* Name){auto* Property=FindFProperty<P>(Class,Name);check(Property);return Property->GetPropertyValue_InContainer(Receiver);}
        int32 Start(FAutomationTestBase& Test)
        {int32 Result=INDEX_NONE;FAngelscriptEngineScope Scope(*Program.Owner(),Receiver);auto* Function=Receiver->FindFunction(TEXT("Start"));if(!Test.TestNotNull(TEXT("Actual script start function"),Function)||!ExecuteGeneratedIntEventOnGameThread(Receiver,Function,Result))return INDEX_NONE;return Result;}
        bool Wait()
        {for(int32 Tick=0;Tick<90;++Tick){if(Read(TEXT("LineCount"))>=1&&Read(TEXT("OverlapCount"))>=1)return true;TickWorld(Program,World(),1.0f/60.0f,1);}return false;}
    };
    asIScriptFunction* Find(asIScriptModule& Module,const ANSICHAR* Name)
    {asIScriptFunction* Result=nullptr;for(asUINT I=0;I<Module.GetFunctionCount();++I){auto* F=Module.GetFunctionByIndex(I);if(F&&FCStringAnsi::Strcmp(F->GetName(),Name)==0){if(!TestRunner->TestNull(TEXT("Unique control function"),Result))return nullptr;Result=F;}}TestRunner->TestNotNull(TEXT("Control function exists"),Result);return Result;}
public:
    void HandleUnionAliasesMatchNativeSlotsWithoutChangingTransactionalFlag()
    {
        FFixture F;ASSERT_THAT(IsTrue(F.Create(*TestRunner)));FAngelscriptEngineScope Scope(*F.Program.Owner(),F.Receiver);auto& SDK=*F.Module().GetEngine();auto* Function=Find(F.Module(),"HandleAlias");ASSERT_THAT(IsNotNull(Function));ASSERT_THAT(AreEqual(asUINT(1),Function->GetParamCount()));ASSERT_THAT(AreEqual(int32(asTYPEID_INT32),Function->GetReturnTypeId()));
        FTraceHandle Value(7,9,true);const FTraceHandle Expected(uint32(0x80000001),uint32(0xf1234567),true);asIScriptContext* Context=SDK.CreateContext();ASSERT_THAT(IsNotNull(Context));ON_SCOPE_EXIT{Context->Release();};ASSERT_THAT(AreEqual(int32(asSUCCESS),Context->Prepare(Function)));ASSERT_THAT(AreEqual(int32(asSUCCESS),Context->SetArgAddress(0,&Value)));ASSERT_THAT(AreEqual(int32(asEXECUTION_FINISHED),Context->Execute()));ASSERT_THAT(AreEqual(1,int32(Context->GetReturnDWord())));ASSERT_THAT(AreEqual(Expected._Handle,Value._Handle));ASSERT_THAT(AreEqual(Expected._Data.FrameNumber,Value._Data.FrameNumber));ASSERT_THAT(AreEqual(Expected._Data.Index,Value._Data.Index));ASSERT_THAT(IsTrue(Value.bTransactional));
    }
    void RejectedDelegateTargetsPreserveBindingAndExecutionContextCanRetry()
    {
        FFixture F;ASSERT_THAT(IsTrue(F.Create(*TestRunner)));FAngelscriptEngineScope Scope(*F.Program.Owner(),F.Receiver);auto& SDK=*F.Module().GetEngine();FScriptTraceDelegate Trace;Trace.BindUFunction(F.Receiver,TEXT("OnLine"));FScriptOverlapDelegate Overlap;Overlap.BindUFunction(F.Receiver,TEXT("OnOverlap"));
        asIScriptContext* Context=SDK.CreateContext();ASSERT_THAT(IsNotNull(Context));ON_SCOPE_EXIT{Context->Release();};
        struct FBad{const ANSICHAR* Function;void* Delegate;UObject* Target;const TCHAR* Message;};const FBad Cases[]={{"BindTraceBad",&Trace,F.Receiver,TEXT("not compatible")},{"BindTraceMissing",&Trace,F.Receiver,TEXT("Could not find function")},{"BindTraceGood",&Trace,nullptr,TEXT("Null object")},{"BindOverlapBad",&Overlap,F.Receiver,TEXT("not compatible")}};
        for(const auto& Case:Cases)
        {
            auto* Function=Find(F.Module(),Case.Function);ASSERT_THAT(IsNotNull(Function));ASSERT_THAT(AreEqual(asUINT(2),Function->GetParamCount()));ASSERT_THAT(AreEqual(int32(asTYPEID_VOID),Function->GetReturnTypeId()));
            ASSERT_THAT(AreEqual(int32(asSUCCESS),Context->Prepare(Function)));ASSERT_THAT(AreEqual(int32(asSUCCESS),Context->SetArgAddress(0,Case.Delegate)));ASSERT_THAT(AreEqual(int32(asSUCCESS),Context->SetArgObject(1,Case.Target)));ASSERT_THAT(AreEqual(int32(asEXECUTION_EXCEPTION),Context->Execute()));ASSERT_THAT(IsTrue(FString(UTF8_TO_TCHAR(Context->GetExceptionString())).Contains(Case.Message)));ASSERT_THAT(IsTrue(Trace.GetUObject()==F.Receiver));ASSERT_THAT(AreEqual(FName(TEXT("OnLine")),Trace.GetFunctionName()));ASSERT_THAT(IsTrue(Overlap.GetUObject()==F.Receiver));ASSERT_THAT(AreEqual(FName(TEXT("OnOverlap")),Overlap.GetFunctionName()));ASSERT_THAT(AreEqual(int32(asSUCCESS),Context->Unprepare()));
        }
        ASSERT_THAT(AreEqual(int32(asSUCCESS),Context->Prepare(Find(F.Module(),"BindTraceGood"))));ASSERT_THAT(AreEqual(int32(asSUCCESS),Context->SetArgAddress(0,&Trace)));ASSERT_THAT(AreEqual(int32(asSUCCESS),Context->SetArgObject(1,F.Receiver)));ASSERT_THAT(AreEqual(int32(asEXECUTION_FINISHED),Context->Execute()));ASSERT_THAT(IsTrue(Trace.IsBound()));
    }
    void RealAsyncCallbacksPreserveHandlesUnsignedPayloadsAndOwnedNativeArrays()
    {
        FFixture F;ASSERT_THAT(IsTrue(F.Create(*TestRunner)));FHitResult NativeLine;ASSERT_THAT(IsTrue(F.World().LineTraceSingleByChannel(NativeLine,FVector(-200,0,0),FVector(200,0,0),ECC_Visibility)));TArray<FOverlapResult> NativeOverlaps;ASSERT_THAT(IsTrue(F.World().OverlapMultiByChannel(NativeOverlaps,FVector::ZeroVector,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeBox(FVector(30,30,30)))));
        ASSERT_THAT(AreEqual(1,F.Start(*TestRunner)));ASSERT_THAT(IsTrue(F.Wait()));ASSERT_THAT(AreEqual(1,F.Read(TEXT("LineCount"))));ASSERT_THAT(AreEqual(1,F.Read(TEXT("OverlapCount"))));ASSERT_THAT(AreEqual(uint32(0x80000001),F.Value<FUInt32Property,uint32>(TEXT("LastLineUser"))));ASSERT_THAT(AreEqual(uint32(0xf1234567),F.Value<FUInt32Property,uint32>(TEXT("LastOverlapUser"))));ASSERT_THAT(AreEqual(F.Value<FUInt64Property,uint64>(TEXT("SubmittedLineHandle")),F.Value<FUInt64Property,uint64>(TEXT("LastLineHandle"))));ASSERT_THAT(AreEqual(F.Value<FUInt64Property,uint64>(TEXT("SubmittedOverlapHandle")),F.Value<FUInt64Property,uint64>(TEXT("LastOverlapHandle"))));
        auto* HitProperty=FindFProperty<FArrayProperty>(F.Class,TEXT("SavedHits"));auto* OverlapProperty=FindFProperty<FArrayProperty>(F.Class,TEXT("SavedOverlaps"));ASSERT_THAT(IsNotNull(HitProperty));ASSERT_THAT(IsNotNull(OverlapProperty));ASSERT_THAT(IsTrue(CastField<FStructProperty>(HitProperty->Inner)->Struct==FHitResult::StaticStruct()));ASSERT_THAT(IsTrue(CastField<FStructProperty>(OverlapProperty->Inner)->Struct==FOverlapResult::StaticStruct()));
        FScriptArrayHelper Hits(HitProperty,HitProperty->ContainerPtrToValuePtr<void>(F.Receiver)),Overlaps(OverlapProperty,OverlapProperty->ContainerPtrToValuePtr<void>(F.Receiver));ASSERT_THAT(AreEqual(1,Hits.Num()));ASSERT_THAT(AreEqual(NativeOverlaps.Num(),Overlaps.Num()));const auto& Hit=*reinterpret_cast<const FHitResult*>(Hits.GetRawPtr(0));ASSERT_THAT(IsTrue(Hit.GetActor()==NativeLine.GetActor()));ASSERT_THAT(IsTrue(Hit.GetComponent()==NativeLine.GetComponent()));ASSERT_THAT(IsTrue(Hit.ImpactPoint.Equals(NativeLine.ImpactPoint,0.001)));ASSERT_THAT(IsTrue(Hit.ImpactNormal.Equals(NativeLine.ImpactNormal,0.001)));ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Hit.Distance,NativeLine.Distance,0.001f)));
        for(int32 I=0;I<Overlaps.Num();++I){const auto& Actual=*reinterpret_cast<const FOverlapResult*>(Overlaps.GetRawPtr(I));ASSERT_THAT(IsTrue(Actual.GetActor()==NativeOverlaps[I].GetActor()));ASSERT_THAT(IsTrue(Actual.GetComponent()==NativeOverlaps[I].GetComponent()));ASSERT_THAT(IsTrue(Actual.bBlockingHit==NativeOverlaps[I].bBlockingHit));}
        TickWorld(F.Program,F.World(),1.0f/60.0f,3);ASSERT_THAT(AreEqual(1,F.Read(TEXT("LineCount"))));ASSERT_THAT(AreEqual(1,F.Read(TEXT("OverlapCount"))));ASSERT_THAT(AreEqual(1,Hits.Num()));ASSERT_THAT(IsTrue(reinterpret_cast<const FHitResult*>(Hits.GetRawPtr(0))->GetActor()==F.Target));
    }
    void DestroyedReceiverIsNotInvokedByPendingNativeQueries()
    {
        FFixture F;ASSERT_THAT(IsTrue(F.Create(*TestRunner)));ASSERT_THAT(AreEqual(1,F.Start(*TestRunner)));ASSERT_THAT(IsTrue(F.Receiver->Destroy()));TickWorld(F.Program,F.World(),1.0f/60.0f,5);
        AngelscriptBoundValueTest::FBoundValueVmInvoker Read(*TestRunner,F.Module(),TEXT("int ReadDeliveredTotal()"));ASSERT_THAT(IsTrue(Read.IsValid()));ASSERT_THAT(AreEqual(0,Read.CallAndReturn<int32>(INDEX_NONE)));
    }
};

TEST_CASE("AngelscriptBind.Game.NativeWorldCollisionAsyncContracts.HandleUnionAliasesMatchNativeSlotsWithoutChangingTransactionalFlag", "[Game][NativeWorldCollisionAsyncContracts]")
{
	FBindFixture_RuntimeNativeWorldCollisionAsyncContractTests_NativeWorldCollisionAsyncContracts_0 FixtureInstance;
	FixtureInstance.HandleUnionAliasesMatchNativeSlotsWithoutChangingTransactionalFlag();
}
TEST_CASE("AngelscriptBind.Game.NativeWorldCollisionAsyncContracts.RejectedDelegateTargetsPreserveBindingAndExecutionContextCanRetry", "[Game][NativeWorldCollisionAsyncContracts]")
{
	FBindFixture_RuntimeNativeWorldCollisionAsyncContractTests_NativeWorldCollisionAsyncContracts_0 FixtureInstance;
	FixtureInstance.RejectedDelegateTargetsPreserveBindingAndExecutionContextCanRetry();
}
TEST_CASE("AngelscriptBind.Game.NativeWorldCollisionAsyncContracts.RealAsyncCallbacksPreserveHandlesUnsignedPayloadsAndOwnedNativeArrays", "[Game][NativeWorldCollisionAsyncContracts]")
{
	FBindFixture_RuntimeNativeWorldCollisionAsyncContractTests_NativeWorldCollisionAsyncContracts_0 FixtureInstance;
	FixtureInstance.RealAsyncCallbacksPreserveHandlesUnsignedPayloadsAndOwnedNativeArrays();
}
TEST_CASE("AngelscriptBind.Game.NativeWorldCollisionAsyncContracts.DestroyedReceiverIsNotInvokedByPendingNativeQueries", "[Game][NativeWorldCollisionAsyncContracts]")
{
	FBindFixture_RuntimeNativeWorldCollisionAsyncContractTests_NativeWorldCollisionAsyncContracts_0 FixtureInstance;
	FixtureInstance.DestroyedReceiverIsNotInvokedByPendingNativeQueries();
}

#endif
