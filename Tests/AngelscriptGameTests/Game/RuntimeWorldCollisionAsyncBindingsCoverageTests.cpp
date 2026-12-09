#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Core/AngelscriptEngine.h"
#include "ClassGenerator/ASFunction.h"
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
#if WITH_ANGELSCRIPT_TESTS
namespace WorldCollisionAsyncCoverageHelpers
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
using namespace WorldCollisionAsyncCoverageHelpers;

struct FBindFixture_RuntimeWorldCollisionAsyncBindingsCoverageTests_WorldCollisionAsyncBindingsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using WorldCollisionAsyncBindingsCoverage = FBindFixture_RuntimeWorldCollisionAsyncBindingsCoverageTests_WorldCollisionAsyncBindingsCoverage_0;

	inline static const FName AsyncModuleName = FName(TEXT("ASWorldCollisionAsyncEntrypointSmoke"));
	inline static const FString AsyncFilename = FString(TEXT("WorldCollisionAsyncEntrypointSmoke.as"));
	inline static const FName AsyncClassName = FName(TEXT("ATestWorldCollisionAsyncEntrypointSmoke"));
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
		UFunction* Function = FindGeneratedFunction(OwnerClass, FunctionName);
		if (!LocalAssert.IsNotNull(
			Function,
			*FString::Printf(TEXT("World collision async method '%s' should exist"), *FunctionName.ToString())))
		{
			return false;
		}

		return LocalAssert.IsTrue(
			ExecuteGeneratedIntEventOnGameThread(Object, Function, OutResult),
			*FString::Printf(TEXT("World collision async method '%s' should execute"), *FunctionName.ToString()));
	}

	static bool WaitForAsyncCallbacks(
		FAutomationTestBase& Test,
		FAsyncCollisionRuntime& Program,
		UWorld& World,
		AActor& ScriptActor)
	{
		FNoDiscardAsserter LocalAssert(Test);
		FIntProperty* LineCallbackCountProperty = FindFProperty<FIntProperty>(ScriptActor.GetClass(), TEXT("LineCallbackCount"));
		FIntProperty* OverlapCallbackCountProperty = FindFProperty<FIntProperty>(ScriptActor.GetClass(), TEXT("OverlapCallbackCount"));
		bool bHasCallbackProperties = true;
		bHasCallbackProperties &= LocalAssert.IsNotNull(LineCallbackCountProperty, TEXT("World collision async actor should expose LineCallbackCount"));
		bHasCallbackProperties &= LocalAssert.IsNotNull(OverlapCallbackCountProperty, TEXT("World collision async actor should expose OverlapCallbackCount"));
		if (!bHasCallbackProperties)
		{
			return false;
		}

		for (int32 TickIndex = 0; TickIndex < MaxTickCount; ++TickIndex)
		{
			const int32 LineCallbackCount = LineCallbackCountProperty->GetPropertyValue_InContainer(&ScriptActor);
			const int32 OverlapCallbackCount = OverlapCallbackCountProperty->GetPropertyValue_InContainer(&ScriptActor);
			if (LineCallbackCount >= 1 && OverlapCallbackCount >= 1)
			{
				return true;
			}

			WorldCollisionAsyncCoverageHelpers::TickWorld(Program, World, TickDeltaTime, 1);
		}

		Test.AddError(FString::Printf(
			TEXT("Async world-collision contract callbacks did not arrive within %d ticks."),
			MaxTickCount));
		return false;
	}

public:
	void AsyncTraceRegistrationSmoke()
	{
		FAsyncCollisionRuntime Program;
		UClass* ScriptClass = WorldCollisionAsyncCoverageHelpers::CompileScriptModule(
			*TestRunner,
			Program,
			AsyncModuleName,
			AsyncFilename,
			TEXT(R"AS(
				UCLASS()
				class ATestWorldCollisionAsyncEntrypointSmoke : AActor
				{
					UPROPERTY()
					int LineCallbackCount = 0;

					UPROPERTY()
					int OverlapCallbackCount = 0;

					UPROPERTY()
					int LineHandleValidInitially = 0;

					UPROPERTY()
					int OverlapHandleValidInitially = 0;

					FTraceHandle LineHandle;
					FTraceHandle OverlapHandle;

					UFUNCTION()
					int VerifyTraceValueSurface()
					{
						FTraceHandle DefaultHandle;
						FTraceHandle ExplicitHandle(42);
						FTraceHandle EqualHandle(42);
						bool bHandlesInitiallyEqual = ExplicitHandle == EqualHandle;
						uint64 InitialHandleValue = ExplicitHandle._Handle;
						ExplicitHandle._FrameNumber = 7;
						ExplicitHandle._Index = 9;

						FTraceDatum TraceDatum;
						TraceDatum.Start = FVector(1.0f, 2.0f, 3.0f);
						TraceDatum.End = FVector(4.0f, 5.0f, 6.0f);
						TraceDatum.Rot = FQuat::Identity;
						TraceDatum.TraceType = EAsyncTraceType::Multi;
						TraceDatum.TraceChannel = ECollisionChannel::ECC_Visibility;
						TraceDatum.UserData = 77;

						FOverlapDatum OverlapDatum;
						OverlapDatum.Pos = FVector(7.0f, 8.0f, 9.0f);
						OverlapDatum.Rot = FQuat::Identity;
						OverlapDatum.TraceChannel = ECollisionChannel::ECC_WorldDynamic;
						OverlapDatum.UserData = 88;

						return !DefaultHandle.IsValid()
							&& DefaultHandle._Handle == 0
							&& ExplicitHandle.IsValid()
							&& InitialHandleValue == 42
							&& bHandlesInitiallyEqual
							&& !(ExplicitHandle == EqualHandle)
							&& ExplicitHandle._FrameNumber == 7
							&& ExplicitHandle._Index == 9
							&& TraceDatum.Start == FVector(1.0f, 2.0f, 3.0f)
							&& TraceDatum.End == FVector(4.0f, 5.0f, 6.0f)
							&& TraceDatum.Rot == FQuat::Identity
							&& TraceDatum.OutHits.Num() == 0
							&& TraceDatum.TraceType == EAsyncTraceType::Multi
							&& TraceDatum.TraceChannel == ECollisionChannel::ECC_Visibility
							&& TraceDatum.UserData == 77
							&& OverlapDatum.Pos == FVector(7.0f, 8.0f, 9.0f)
							&& OverlapDatum.Rot == FQuat::Identity
							&& OverlapDatum.OutOverlaps.Num() == 0
							&& OverlapDatum.TraceChannel == ECollisionChannel::ECC_WorldDynamic
							&& OverlapDatum.UserData == 88
							&& EAsyncTraceType::Test != EAsyncTraceType::Single
							&& EAsyncTraceType::Single != EAsyncTraceType::Multi ? 1 : 0;
					}

					UFUNCTION()
					int VerifyInvalidQueryHelpers()
					{
						FTraceHandle InvalidHandle;
						FTraceDatum TraceDatum;
						FOverlapDatum OverlapDatum;

						UWorld World = GetWorld();
						return !World.QueryTraceData(InvalidHandle, TraceDatum)
							&& !World.QueryOverlapData(InvalidHandle, OverlapDatum)
							&& !World.IsTraceHandleValid(InvalidHandle, false)
							&& !World.IsTraceHandleValid(InvalidHandle, true) ? 1 : 0;
					}

					UFUNCTION()
					int StartAsyncQueries()
					{
						UWorld World = GetWorld();
						FScriptTraceDelegate LineDelegate;
						LineDelegate.BindUFunction(this, FName("HandleLineTrace"));
						LineHandle = World.AsyncLineTraceByChannel(
							EAsyncTraceType::Single,
							FVector(-200.0f, 0.0f, 0.0f),
							FVector(200.0f, 0.0f, 0.0f),
							ECollisionChannel::ECC_Visibility,
							FCollisionQueryParams::DefaultQueryParam,
							FCollisionResponseParams::DefaultResponseParam,
							LineDelegate,
							77);
						LineHandleValidInitially = World.IsTraceHandleValid(LineHandle, false) ? 1 : 0;

						FCollisionShape Shape = FCollisionShape::MakeBox(FVector(30.0f, 30.0f, 30.0f));
						FScriptOverlapDelegate OverlapDelegate;
						OverlapDelegate.BindUFunction(this, FName("HandleOverlapTrace"));
						OverlapHandle = World.AsyncOverlapByChannel(
							FVector::ZeroVector,
							FQuat::Identity,
							ECollisionChannel::ECC_Visibility,
							Shape,
							FCollisionQueryParams::DefaultQueryParam,
							FCollisionResponseParams::DefaultResponseParam,
							OverlapDelegate,
							88);
						OverlapHandleValidInitially = World.IsTraceHandleValid(OverlapHandle, true) ? 1 : 0;

						return LineHandleValidInitially == 1
							&& OverlapHandleValidInitially == 1 ? 1 : 0;
					}

					UFUNCTION()
					void HandleLineTrace(uint64 TraceHandleValue, const TArray<FHitResult>& OutHits, uint32 UserData)
					{
						LineCallbackCount += 1;
					}

					UFUNCTION()
					void HandleOverlapTrace(uint64 TraceHandleValue, const TArray<FOverlapResult>& OutOverlaps, uint32 UserData)
					{
						OverlapCallbackCount += 1;
					}
				}
				)AS"),
			AsyncClassName);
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
			FName(TEXT("AsyncCollisionContractTarget")),
			TargetExtent,
			TargetLocation);
		ASSERT_THAT(IsNotNull(TargetBox, TEXT("World collision async target box should be created")));

		AActor* ScriptActor = WorldCollisionAsyncCoverageHelpers::SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(ScriptActor, TEXT("World collision async script actor should spawn")));
		if (ScriptActor == nullptr)
		{
			return;
		}

		WorldCollisionAsyncCoverageHelpers::BeginPlayActor(Program, *ScriptActor);

		UWorld* World = TargetActor.GetWorld();
		ASSERT_THAT(IsNotNull(World, TEXT("World collision async test should access the spawned test world")));
		if (World == nullptr)
		{
			return;
		}

		int32 StartResult = 0;
		int32 TraceValueSurfaceResult = 0;
		int32 InvalidQueryHelpersResult = 0;
		if (!ExecuteGeneratedIntMethod(*TestRunner, ScriptActor, ScriptClass, TEXT("VerifyTraceValueSurface"), TraceValueSurfaceResult)
			|| !ExecuteGeneratedIntMethod(*TestRunner, ScriptActor, ScriptClass, TEXT("VerifyInvalidQueryHelpers"), InvalidQueryHelpersResult))
		{
			return;
		}
		ASSERT_THAT(AreEqual(1, TraceValueSurfaceResult, TEXT("Trace handle and datum value bindings should preserve constructor, property, enum, and equality behavior")));
		ASSERT_THAT(AreEqual(1, InvalidQueryHelpersResult, TEXT("Invalid trace handles should safely dispatch through query and validity wrappers")));

		if (!ExecuteGeneratedIntMethod(*TestRunner, ScriptActor, ScriptClass, TEXT("StartAsyncQueries"), StartResult))
		{
			return;
		}
		ASSERT_THAT(AreEqual(1, StartResult, TEXT("Async trace and overlap bindings should register and return initially valid handles")));

		if (!WaitForAsyncCallbacks(*TestRunner, Program, *World, *ScriptActor))
		{
			return;
		}

		int32 LineCallbackCount = 0;
		int32 OverlapCallbackCount = 0;
		int32 LineHandleValidInitially = 0;
		int32 OverlapHandleValidInitially = 0;
		if (!WorldCollisionAsyncCoverageHelpers::ReadIntPropertyChecked(*TestRunner, ScriptActor, TEXT("LineCallbackCount"), LineCallbackCount)
			|| !WorldCollisionAsyncCoverageHelpers::ReadIntPropertyChecked(*TestRunner, ScriptActor, TEXT("OverlapCallbackCount"), OverlapCallbackCount)
			|| !WorldCollisionAsyncCoverageHelpers::ReadIntPropertyChecked(*TestRunner, ScriptActor, TEXT("LineHandleValidInitially"), LineHandleValidInitially)
			|| !WorldCollisionAsyncCoverageHelpers::ReadIntPropertyChecked(*TestRunner, ScriptActor, TEXT("OverlapHandleValidInitially"), OverlapHandleValidInitially))
		{
			return;
		}

		ASSERT_THAT(IsTrue(LineCallbackCount >= 1, TEXT("Async line trace binding should reach its script delegate")));
		ASSERT_THAT(IsTrue(OverlapCallbackCount >= 1, TEXT("Async overlap binding should reach its script delegate")));
		ASSERT_THAT(AreEqual(1, LineHandleValidInitially, TEXT("Async line trace binding should expose a valid handle")));
		ASSERT_THAT(AreEqual(1, OverlapHandleValidInitially, TEXT("Async overlap binding should expose a valid handle")));
	}
};

TEST_CASE("AngelscriptBind.Game.WorldCollisionAsyncBindingsCoverage.AsyncTraceRegistrationSmoke", "[Game][WorldCollisionAsyncBindingsCoverage]")
{
	FBindFixture_RuntimeWorldCollisionAsyncBindingsCoverageTests_WorldCollisionAsyncBindingsCoverage_0 FixtureInstance;
	FixtureInstance.AsyncTraceRegistrationSmoke();
}

#endif
