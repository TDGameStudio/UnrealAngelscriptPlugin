#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "ClassGenerator/ASFunction.h"
#include "Components/ActorTestSpawner.h"
#include "Components/ActorComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/UnrealType.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace WorldCollisionAsyncSweepCoverageHelpers
{
    struct FAsyncCollisionRuntime
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        FAngelscriptRuntime Runtime;
        FAngelscriptEngine* Owner(){return Runtime.IsReady()?FAngelscriptEngine::TryGetByScriptEngine(Runtime.GetScriptEngine()):nullptr;}
    };
    UClass* CompileScriptModule(FAutomationTestBase& Test,FAsyncCollisionRuntime& Program,FName,const FString& Filename,const FString& Source,FName ClassName)
    {
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/world-collision-async")/Program.Id);
        if(!Test.TestTrue(TEXT("Write exact original async collision disk program"),IFileManager::Get().MakeDirectory(*Root,true)&&FFileHelper::SaveStringToFile(Source,*(Root/Filename))))return nullptr;
        FAngelscriptRuntimeStartupRequest Request{true,true};Request.SourceRoots.Add(Root);Request.ScriptPackageName=TEXT("/Script/ASWorldCollisionAsync_")+Program.Id;Program.Runtime.Start(Request);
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

TEST_CLASS_WITH_FLAGS(WorldCollisionAsyncSweepBindingsCoverage,"Angelscript.UnitTest.Bindings",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	inline static const FName AsyncSweepModuleName = FName(TEXT("ASWorldCollisionAsyncSweepEntrypointSmoke"));
	inline static const FString AsyncSweepFilename = FString(TEXT("WorldCollisionAsyncSweepEntrypointSmoke.as"));
	inline static const FName AsyncSweepClassName = FName(TEXT("ATestWorldCollisionAsyncSweepEntrypointSmoke"));
	inline static const FVector TargetLocation = FVector(0.0f, 0.0f, 0.0f);
	inline static const FVector TargetExtent = FVector(50.0f, 50.0f, 50.0f);
	static constexpr float TickDeltaTime = 1.0f / 60.0f;
	static constexpr int32 MaxTickCount = 90;

	static UBoxComponent* AddCollisionBox(
		AActor& Owner,
		const FName ComponentName,
		const FVector& BoxExtent,
		const FVector& WorldLocation)
	{
		UBoxComponent* BoxComponent = NewObject<UBoxComponent>(&Owner, ComponentName);
		check(BoxComponent != nullptr);

		Owner.AddInstanceComponent(BoxComponent);
		Owner.SetRootComponent(BoxComponent);
		BoxComponent->RegisterComponent();
		BoxComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		BoxComponent->SetCollisionObjectType(ECC_WorldDynamic);
		BoxComponent->SetCollisionResponseToAllChannels(ECR_Block);
		BoxComponent->SetGenerateOverlapEvents(true);
		BoxComponent->SetBoxExtent(BoxExtent);
		BoxComponent->SetWorldLocation(WorldLocation);
		return BoxComponent;
	}

	static bool ExecuteGeneratedIntMethod(
		FAutomationTestBase& Test,
		UObject* Object,
		UClass* OwnerClass,
		FName FunctionName,
		int32& OutResult)
	{
		FNoDiscardAsserter LocalAssert(Test);
		UFunction* Function = WorldCollisionAsyncSweepCoverageHelpers::FindGeneratedFunction(OwnerClass, FunctionName);
		if (!LocalAssert.IsNotNull(
			Function,
			*FString::Printf(TEXT("World collision async sweep method '%s' should exist"), *FunctionName.ToString())))
		{
			return false;
		}

		return LocalAssert.IsTrue(
			WorldCollisionAsyncSweepCoverageHelpers::ExecuteGeneratedIntEventOnGameThread(Object, Function, OutResult),
			*FString::Printf(TEXT("World collision async sweep method '%s' should execute"), *FunctionName.ToString()));
	}

	static bool WaitForAsyncSweepCallbacks(
		FAutomationTestBase& Test,
		WorldCollisionAsyncSweepCoverageHelpers::FAsyncCollisionRuntime& Program,
		UWorld& World,
		AActor& ScriptActor)
	{
		FNoDiscardAsserter LocalAssert(Test);
		FIntProperty* ChannelCallbackCountProperty = FindFProperty<FIntProperty>(ScriptActor.GetClass(), TEXT("ChannelCallbackCount"));
		FIntProperty* ObjectCallbackCountProperty = FindFProperty<FIntProperty>(ScriptActor.GetClass(), TEXT("ObjectCallbackCount"));
		FIntProperty* ProfileCallbackCountProperty = FindFProperty<FIntProperty>(ScriptActor.GetClass(), TEXT("ProfileCallbackCount"));
		bool bHasCallbackProperties = true;
		bHasCallbackProperties &= LocalAssert.IsNotNull(ChannelCallbackCountProperty, TEXT("Async sweep actor should expose ChannelCallbackCount"));
		bHasCallbackProperties &= LocalAssert.IsNotNull(ObjectCallbackCountProperty, TEXT("Async sweep actor should expose ObjectCallbackCount"));
		bHasCallbackProperties &= LocalAssert.IsNotNull(ProfileCallbackCountProperty, TEXT("Async sweep actor should expose ProfileCallbackCount"));
		if (!bHasCallbackProperties)
		{
			return false;
		}

		for (int32 TickIndex = 0; TickIndex < MaxTickCount; ++TickIndex)
		{
			const int32 ChannelCallbackCount = ChannelCallbackCountProperty->GetPropertyValue_InContainer(&ScriptActor);
			const int32 ObjectCallbackCount = ObjectCallbackCountProperty->GetPropertyValue_InContainer(&ScriptActor);
			const int32 ProfileCallbackCount = ProfileCallbackCountProperty->GetPropertyValue_InContainer(&ScriptActor);
			if (ChannelCallbackCount >= 1 && ObjectCallbackCount >= 1 && ProfileCallbackCount >= 1)
			{
				return true;
			}

			WorldCollisionAsyncSweepCoverageHelpers::TickWorld(Program, World, TickDeltaTime, 1);
		}

		Test.AddError(FString::Printf(
			TEXT("Async sweep contract callbacks did not arrive within %d ticks."),
			MaxTickCount));
		return false;
	}

public:
	TEST_METHOD(AsyncSweepRegistrationSmoke)
	{
		WorldCollisionAsyncSweepCoverageHelpers::FAsyncCollisionRuntime Program;
		UClass* ScriptClass = WorldCollisionAsyncSweepCoverageHelpers::CompileScriptModule(
			*TestRunner,
			Program,
			AsyncSweepModuleName,
			AsyncSweepFilename,
			TEXT(R"AS(
				UCLASS()
				class ATestWorldCollisionAsyncSweepEntrypointSmoke : AActor
				{
					UPROPERTY()
					int ChannelCallbackCount = 0;

					UPROPERTY()
					int ObjectCallbackCount = 0;

					UPROPERTY()
					int ProfileCallbackCount = 0;

					UPROPERTY()
					int ChannelHandleValidInitially = 0;

					UPROPERTY()
					int ObjectHandleValidInitially = 0;

					UPROPERTY()
					int ProfileHandleValidInitially = 0;

					FTraceHandle ChannelHandle;
					FTraceHandle ObjectHandle;
					FTraceHandle ProfileHandle;

					UFUNCTION()
					int StartAsyncSweeps()
					{
						const FCollisionShape Shape = FCollisionShape::MakeBox(FVector(30.0f, 30.0f, 30.0f));

						FScriptTraceDelegate ChannelDelegate;
						ChannelDelegate.BindUFunction(this, n"HandleChannelSweep");
						ChannelHandle = System::AsyncSweepByChannel(
							EAsyncTraceType::Single,
							FVector(-200.0f, 0.0f, 0.0f),
							FVector(200.0f, 0.0f, 0.0f),
							FQuat::Identity,
							ECollisionChannel::ECC_Visibility,
							Shape,
							FCollisionQueryParams::DefaultQueryParam,
							FCollisionResponseParams::DefaultResponseParam,
							ChannelDelegate,
							101);
						ChannelHandleValidInitially = System::IsTraceHandleValid(ChannelHandle, false) ? 1 : 0;

						FCollisionObjectQueryParams ObjectQueryParams;
						ObjectQueryParams.AddObjectTypesToQuery(ECollisionChannel::ECC_WorldDynamic);
						FScriptTraceDelegate ObjectDelegate;
						ObjectDelegate.BindUFunction(this, n"HandleObjectSweep");
						ObjectHandle = System::AsyncSweepByObjectType(
							EAsyncTraceType::Single,
							FVector(-200.0f, 0.0f, 0.0f),
							FVector(200.0f, 0.0f, 0.0f),
							FQuat::Identity,
							ObjectQueryParams,
							Shape,
							FCollisionQueryParams::DefaultQueryParam,
							ObjectDelegate,
							202);
						ObjectHandleValidInitially = System::IsTraceHandleValid(ObjectHandle, false) ? 1 : 0;

						FScriptTraceDelegate ProfileDelegate;
						ProfileDelegate.BindUFunction(this, n"HandleProfileSweep");
						ProfileHandle = System::AsyncSweepByProfile(
							EAsyncTraceType::Single,
							FVector(-200.0f, 0.0f, 0.0f),
							FVector(200.0f, 0.0f, 0.0f),
							FQuat::Identity,
							CollisionProfile::BlockAllDynamic,
							Shape,
							FCollisionQueryParams::DefaultQueryParam,
							ProfileDelegate,
							303);
						ProfileHandleValidInitially = System::IsTraceHandleValid(ProfileHandle, false) ? 1 : 0;

						return ChannelHandleValidInitially == 1
							&& ObjectHandleValidInitially == 1
							&& ProfileHandleValidInitially == 1 ? 1 : 0;
					}

					UFUNCTION()
					void HandleChannelSweep(uint64 TraceHandleValue, const TArray<FHitResult>& OutHits, uint32 UserData)
					{
						ChannelCallbackCount += 1;
					}

					UFUNCTION()
					void HandleObjectSweep(uint64 TraceHandleValue, const TArray<FHitResult>& OutHits, uint32 UserData)
					{
						ObjectCallbackCount += 1;
					}

					UFUNCTION()
					void HandleProfileSweep(uint64 TraceHandleValue, const TArray<FHitResult>& OutHits, uint32 UserData)
					{
						ProfileCallbackCount += 1;
					}
				}
				)AS"),
			AsyncSweepClassName);
		if (ScriptClass == nullptr)
		{
			return;
		}

		FAngelscriptEngine* Owner=Program.Owner();
		ASSERT_THAT(IsNotNull(Owner));if(!Owner)return;
		FAngelscriptEngineScope RuntimeScope(*Owner);

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();

		AActor& TargetActor = Spawner.SpawnActor<AActor>();
		UBoxComponent* TargetBox = AddCollisionBox(
			TargetActor,
			FName(TEXT("AsyncSweepContractTarget")),
			TargetExtent,
			TargetLocation);
		ASSERT_THAT(IsNotNull(TargetBox, TEXT("Async sweep blocking box should be created")));

		AActor* ScriptActor = WorldCollisionAsyncSweepCoverageHelpers::SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(ScriptActor, TEXT("Async sweep script actor should spawn")));
		if (ScriptActor == nullptr)
		{
			return;
		}

		WorldCollisionAsyncSweepCoverageHelpers::BeginPlayActor(Program, *ScriptActor);

		UWorld* World = TargetActor.GetWorld();
		ASSERT_THAT(IsNotNull(World, TEXT("Async sweep test should access the spawned world")));
		if (World == nullptr)
		{
			return;
		}

		int32 StartResult = 0;
		if (!ExecuteGeneratedIntMethod(*TestRunner, ScriptActor, ScriptClass, TEXT("StartAsyncSweeps"), StartResult))
		{
			return;
		}
		ASSERT_THAT(AreEqual(1, StartResult, TEXT("Async sweep bindings should register and return initially valid handles")));

		if (!WaitForAsyncSweepCallbacks(*TestRunner, Program, *World, *ScriptActor))
		{
			return;
		}

		int32 ChannelCallbackCount = 0;
		int32 ObjectCallbackCount = 0;
		int32 ProfileCallbackCount = 0;
		int32 ChannelHandleValidInitially = 0;
		int32 ObjectHandleValidInitially = 0;
		int32 ProfileHandleValidInitially = 0;
		if (!WorldCollisionAsyncSweepCoverageHelpers::ReadIntPropertyChecked(*TestRunner, ScriptActor, TEXT("ChannelCallbackCount"), ChannelCallbackCount)
			|| !WorldCollisionAsyncSweepCoverageHelpers::ReadIntPropertyChecked(*TestRunner, ScriptActor, TEXT("ObjectCallbackCount"), ObjectCallbackCount)
			|| !WorldCollisionAsyncSweepCoverageHelpers::ReadIntPropertyChecked(*TestRunner, ScriptActor, TEXT("ProfileCallbackCount"), ProfileCallbackCount)
			|| !WorldCollisionAsyncSweepCoverageHelpers::ReadIntPropertyChecked(*TestRunner, ScriptActor, TEXT("ChannelHandleValidInitially"), ChannelHandleValidInitially)
			|| !WorldCollisionAsyncSweepCoverageHelpers::ReadIntPropertyChecked(*TestRunner, ScriptActor, TEXT("ObjectHandleValidInitially"), ObjectHandleValidInitially)
			|| !WorldCollisionAsyncSweepCoverageHelpers::ReadIntPropertyChecked(*TestRunner, ScriptActor, TEXT("ProfileHandleValidInitially"), ProfileHandleValidInitially))
		{
			return;
		}

		ASSERT_THAT(IsTrue(ChannelCallbackCount >= 1, TEXT("AsyncSweepByChannel binding should reach its script delegate")));
		ASSERT_THAT(IsTrue(ObjectCallbackCount >= 1, TEXT("AsyncSweepByObjectType binding should reach its script delegate")));
		ASSERT_THAT(IsTrue(ProfileCallbackCount >= 1, TEXT("AsyncSweepByProfile binding should reach its script delegate")));
		ASSERT_THAT(AreEqual(1, ChannelHandleValidInitially, TEXT("AsyncSweepByChannel should expose a valid handle")));
		ASSERT_THAT(AreEqual(1, ObjectHandleValidInitially, TEXT("AsyncSweepByObjectType should expose a valid handle")));
		ASSERT_THAT(AreEqual(1, ProfileHandleValidInitially, TEXT("AsyncSweepByProfile should expose a valid handle")));
	}
};
#endif
