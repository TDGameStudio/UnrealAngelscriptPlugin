#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Engine/EngineTypes.h"
#include "Core/AngelscriptEngine.h"
#include "ClassGenerator/ASClass.h"
#include "ClassGenerator/ASFunction.h"
#include "Components/ActorComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Engine/EngineBaseTypes.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/GarbageCollection.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace
{
	struct FRuntimeWorldSource
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/world-lifecycle") / Id);
		bool Write(const FString& Source) const
		{
			return IFileManager::Get().MakeDirectory(*Root, true)
				&& FFileHelper::SaveStringToFile(Source, *(Root / TEXT("WorldLifecycle.as")));
		}
		FAngelscriptEngineStartupRequest Request() const
		{
			FAngelscriptEngineStartupRequest Result{true, true}; Result.SourceRoots.Add(Root);
			Result.ScriptPackageName = TEXT("/Script/AngelscriptWorld_") + Id; return Result;
		}
	};
	struct FRuntimeWorldFixture
	{
		TStrongObjectPtr<UGameInstance> Instance;
		UWorld* World = nullptr;
		bool Create()
		{
			if (!GEngine) return false;
			Instance.Reset(NewObject<UGameInstance>(GEngine));
			AngelscriptBindTests::InitializeHeadlessStandalone(Instance, FName(*(TEXT("ASRuntimeWorld_") + FGuid::NewGuid().ToString(EGuidFormats::Digits))), GetTransientPackage());
			World = Instance->GetWorld(); if (!World) return false;
			FURL URL; URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
			if (!World->SetGameMode(URL)) return false;
			World->InitializeActorsForPlay(URL);
			return World->AreActorsInitialized();
		}
		void Begin() { World->BeginPlay(); }
		void Tick()
		{
			// The engine loop advances this outside UWorld::Tick; synchronous tests must advance it too.
			++GFrameCounter;
			World->Tick(LEVELTICK_All, 0.02f);
		}
		void End() { if (World && World->HasBegunPlay()) World->EndPlay(EEndPlayReason::Quit); }
		void Destroy()
		{
			if (!World) { Instance.Reset(); return; }
			End(); if (!World->bIsTearingDown) World->BeginTearingDown();
			if (Instance) AngelscriptBindTests::ShutdownHeadlessGameInstance(Instance);
			GEngine->ShutdownWorldNetDriver(World);
			World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
			World = nullptr; Instance.Reset();
		}
		~FRuntimeWorldFixture() { Destroy(); }
	};
	int32 ReadWorldInt(const UObject* Object, const TCHAR* Name)
	{
		const auto* Property = Object ? FindFProperty<FIntProperty>(Object->GetClass(), Name) : nullptr;
		return Property ? Property->GetPropertyValue_InContainer(Object) : MIN_int32;
	}
	double ReadWorldDouble(const UObject* Object, const TCHAR* Name)
	{
		const auto* Property = Object ? FindFProperty<FDoubleProperty>(Object->GetClass(), Name) : nullptr;
		return Property ? Property->GetPropertyValue_InContainer(Object) : -1.0;
	}
	FString BasicActorSource()
	{
		return TEXT("class ARuntimeWorldActor : AActor\n{\n UPROPERTY() int Seed = 17;\n ARuntimeWorldActor() { Seed += 5; }\n}\n");
	}
	FString EventSource(const TCHAR* Class, const TCHAR* Base)
	{
		return FString::Printf(TEXT(
			"class %s : %s\n{\n"
			" UPROPERTY() int BeginCount = 0;\n UPROPERTY() int TickCount = 0;\n"
			" UPROPERTY() int EndCount = 0;\n UPROPERTY() int EndReason = -1;\n UPROPERTY() float64 LastDelta = -1.0;\n"
			" UFUNCTION(BlueprintOverride) void BeginPlay() { BeginCount += 1; }\n"
			" UFUNCTION(BlueprintOverride) void Tick(float DeltaSeconds) { TickCount += 1; LastDelta = DeltaSeconds; }\n"
			" UFUNCTION(BlueprintOverride) void EndPlay(EEndPlayReason Reason) { EndCount += 1; EndReason = int(Reason); }\n"
			"}\n"), Class, Base);
	}
	AActor* SpawnRuntimeActor(UWorld* World, UClass* Class)
	{
		return Class && Class->IsChildOf(AActor::StaticClass()) ? World->SpawnActor<AActor>(Class, FTransform::Identity) : nullptr;
	}
}

struct FBindFixture_RuntimeWorldLifecycleTests_WorldLifecycle_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using WorldLifecycle = FBindFixture_RuntimeWorldLifecycleTests_WorldLifecycle_0;

	void NativeFixtureRunsARealGameWorldWithoutScriptRuntime()
	{
		FRuntimeWorldFixture Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
		AActor* Actor = Fixture.World->SpawnActor<AActor>(); ASSERT_THAT(IsNotNull(Actor));
		ASSERT_THAT(IsFalse(Actor->HasActorBegunPlay()));
		Fixture.Begin(); ASSERT_THAT(IsTrue(Fixture.World->HasBegunPlay())); ASSERT_THAT(IsTrue(Actor->HasActorBegunPlay()));
		const double Before = Fixture.World->GetTimeSeconds(); Fixture.Tick();
		ASSERT_THAT(IsTrue(Fixture.World->GetTimeSeconds() > Before));
		Fixture.End(); ASSERT_THAT(IsFalse(Fixture.World->HasBegunPlay())); ASSERT_THAT(IsFalse(Actor->HasActorBegunPlay()));
	}
	void ScriptActorPublishesAndConstructsInARealWorld()
	{
		FRuntimeWorldSource Source; ASSERT_THAT(IsTrue(Source.Write(BasicActorSource())));
		FAngelscriptEngine Runtime; Runtime.Start(Source.Request()); ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("ARuntimeWorldActor")); ASSERT_THAT(IsNotNull(Class));
		ASSERT_THAT(IsTrue(Class->IsChildOf(AActor::StaticClass())));
		ASSERT_THAT(AreEqual(22, ReadWorldInt(Class->GetDefaultObject(), TEXT("Seed"))));
		FRuntimeWorldFixture Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
		AActor* Actor = SpawnRuntimeActor(Fixture.World, Class); ASSERT_THAT(IsNotNull(Actor));
		ASSERT_THAT(IsTrue(Actor->GetWorld() == Fixture.World)); ASSERT_THAT(AreEqual(22, ReadWorldInt(Actor, TEXT("Seed"))));
		ASSERT_THAT(IsTrue(Actor->Destroy()));
	}
	void FStringInterpolationAndFNameLiteralRuntimeValues()
	{
		FRuntimeWorldSource Source;
		ASSERT_THAT(IsTrue(Source.Write(TEXT(R"AS(
UCLASS()
class AFunctionalStringInterpolationActor : AActor
{
	UPROPERTY()
	FString Greeting;

	UPROPERTY()
	FString Composite;

	UPROPERTY()
	bool bFNameLiteralEqualsConstructor = false;

	UPROPERTY()
	bool bFNameLiteralIsCaseInsensitive = false;

	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		FString WhoName = "World";
		Greeting = FString::Format("Hello {0}!", WhoName);

		int32 A = 1;
		int32 B = 2;
		int32 C = 3;
		Composite = FString::Format("{0} {1} in {2}s", A, B, C);

		bFNameLiteralEqualsConstructor = (FName("Tag") == FName("Tag"));
		bFNameLiteralIsCaseInsensitive = (FName("tag") == FName("TAG"));
	}
}
)AS"))));
		FAngelscriptEngine Runtime;
		Runtime.Start(Source.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		FRuntimeWorldFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Create()));
		UClass* ActorClass = Runtime.FindScriptClass(TEXT("AFunctionalStringInterpolationActor"));
		AActor* Actor = SpawnRuntimeActor(Fixture.World, ActorClass);
		ASSERT_THAT(IsNotNull(Actor));
		ASSERT_THAT(IsFalse(Actor->HasActorBegunPlay()));
		Fixture.Begin();
		ASSERT_THAT(IsTrue(Actor->HasActorBegunPlay()));

		const auto* Greeting = FindFProperty<FStrProperty>(ActorClass, TEXT("Greeting"));
		const auto* Composite = FindFProperty<FStrProperty>(ActorClass, TEXT("Composite"));
		const auto* LiteralEquality = FindFProperty<FBoolProperty>(ActorClass, TEXT("bFNameLiteralEqualsConstructor"));
		const auto* CaseInsensitive = FindFProperty<FBoolProperty>(ActorClass, TEXT("bFNameLiteralIsCaseInsensitive"));
		ASSERT_THAT(IsNotNull(Greeting));
		ASSERT_THAT(IsNotNull(Composite));
		ASSERT_THAT(IsNotNull(LiteralEquality));
		ASSERT_THAT(IsNotNull(CaseInsensitive));
		ASSERT_THAT(AreEqual(FString(TEXT("Hello World!")), Greeting->GetPropertyValue_InContainer(Actor),
			TEXT("Greeting should be the interpolated literal 'Hello World!'")));
		ASSERT_THAT(AreEqual(FString(TEXT("1 2 in 3s")), Composite->GetPropertyValue_InContainer(Actor),
			TEXT("Composite should be '1 2 in 3s'")));
		ASSERT_THAT(IsTrue(LiteralEquality->GetPropertyValue_InContainer(Actor),
			TEXT("The FName literal should equal the FName constructor result")));
		ASSERT_THAT(IsTrue(CaseInsensitive->GetPropertyValue_InContainer(Actor),
			TEXT("FName literal equality should be case insensitive")));
	}
	void WorldDispatchesScriptActorBeginTickAndEnd()
	{
		FRuntimeWorldSource Source; ASSERT_THAT(IsTrue(Source.Write(EventSource(TEXT("ARuntimeWorldActor"), TEXT("AActor")))));
		FAngelscriptEngine Runtime; Runtime.Start(Source.Request()); ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		FRuntimeWorldFixture Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
		AActor* Actor = SpawnRuntimeActor(Fixture.World, Runtime.FindScriptClass(TEXT("ARuntimeWorldActor"))); ASSERT_THAT(IsNotNull(Actor));
		ASSERT_THAT(AreEqual(0, ReadWorldInt(Actor, TEXT("BeginCount"))));
		Fixture.Begin(); ASSERT_THAT(AreEqual(1, ReadWorldInt(Actor, TEXT("BeginCount"))));
		ASSERT_THAT(IsTrue(Actor->PrimaryActorTick.bCanEverTick)); Fixture.Tick(); ASSERT_THAT(IsTrue(ReadWorldInt(Actor, TEXT("TickCount")) > 0));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(ReadWorldDouble(Actor, TEXT("LastDelta")), double(0.02f), 0.000001)));
		ASSERT_THAT(IsTrue(Actor->Destroy())); ASSERT_THAT(AreEqual(1, ReadWorldInt(Actor, TEXT("EndCount"))));
		ASSERT_THAT(AreEqual(int32(EEndPlayReason::Destroyed), ReadWorldInt(Actor, TEXT("EndReason"))));
	}
	void DefaultRootComponentSurvivesScriptConstructionAndRegistration()
	{
		FRuntimeWorldSource Source;
		ASSERT_THAT(IsTrue(Source.Write(TEXT("class ARuntimeComponentOwner : AActor\n{\n UPROPERTY(DefaultComponent, RootComponent) USceneComponent Root;\n}\n"))));
		FAngelscriptEngine Runtime; Runtime.Start(Source.Request()); ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		FRuntimeWorldFixture Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
		AActor* Actor = SpawnRuntimeActor(Fixture.World, Runtime.FindScriptClass(TEXT("ARuntimeComponentOwner"))); ASSERT_THAT(IsNotNull(Actor));
		auto* Property = FindFProperty<FObjectProperty>(Actor->GetClass(), TEXT("Root")); ASSERT_THAT(IsNotNull(Property));
		auto* Root = Cast<USceneComponent>(Property->GetObjectPropertyValue_InContainer(Actor)); ASSERT_THAT(IsNotNull(Root));
		ASSERT_THAT(IsTrue(Root == Actor->GetRootComponent())); ASSERT_THAT(IsTrue(Root->GetOwner() == Actor)); ASSERT_THAT(IsTrue(Root->IsRegistered()));
		Fixture.Begin(); ASSERT_THAT(IsTrue(Actor->HasActorBegunPlay())); ASSERT_THAT(IsTrue(Root->HasBegunPlay()));
	}
	void RegisteredScriptComponentReceivesItsOwnerWorldLifecycle()
	{
		FRuntimeWorldSource Source; ASSERT_THAT(IsTrue(Source.Write(EventSource(TEXT("URuntimeWorldComponent"), TEXT("UActorComponent")))));
		FAngelscriptEngine Runtime; Runtime.Start(Source.Request()); ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeWorldComponent")); ASSERT_THAT(IsNotNull(Class)); ASSERT_THAT(IsTrue(Class->IsChildOf(UActorComponent::StaticClass())));
		FRuntimeWorldFixture Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
		AActor* Actor = Fixture.World->SpawnActor<AActor>(); ASSERT_THAT(IsNotNull(Actor));
		auto* Component = NewObject<UActorComponent>(Actor, Class); Actor->AddInstanceComponent(Component); Component->RegisterComponent();
		ASSERT_THAT(IsTrue(Component->IsRegistered())); Fixture.Begin(); ASSERT_THAT(AreEqual(1, ReadWorldInt(Component, TEXT("BeginCount"))));
		Fixture.Tick(); ASSERT_THAT(IsTrue(ReadWorldInt(Component, TEXT("TickCount")) > 0));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(ReadWorldDouble(Component, TEXT("LastDelta")), double(0.02f), 0.000001)));
		Component->DestroyComponent(); ASSERT_THAT(AreEqual(1, ReadWorldInt(Component, TEXT("EndCount"))));
	}
	void EndingOneWorldLeavesTheOtherWorldScriptActorRunning()
	{
		FRuntimeWorldSource Source; ASSERT_THAT(IsTrue(Source.Write(EventSource(TEXT("ARuntimeWorldActor"), TEXT("AActor")))));
		FAngelscriptEngine Runtime; Runtime.Start(Source.Request()); ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		FRuntimeWorldFixture First, Second; ASSERT_THAT(IsTrue(First.Create())); ASSERT_THAT(IsTrue(Second.Create()));
		UClass* Class = Runtime.FindScriptClass(TEXT("ARuntimeWorldActor"));
		AActor* A = SpawnRuntimeActor(First.World, Class); AActor* B = SpawnRuntimeActor(Second.World, Class); ASSERT_THAT(IsNotNull(A)); ASSERT_THAT(IsNotNull(B));
		First.Begin(); Second.Begin(); First.Tick(); Second.Tick();
		const int32 Before = ReadWorldInt(B, TEXT("TickCount"));
		First.End(); ASSERT_THAT(AreEqual(1, ReadWorldInt(A, TEXT("EndCount")))); ASSERT_THAT(AreEqual(0, ReadWorldInt(B, TEXT("EndCount"))));
		Second.Tick(); ASSERT_THAT(IsTrue(ReadWorldInt(B, TEXT("TickCount")) > Before)); ASSERT_THAT(IsTrue(Runtime.IsReady()));
	}
	void StopRetiresActorCallbackRoutesWhileTheNativeWorldRemainsAlive()
	{
		FRuntimeWorldSource Source; ASSERT_THAT(IsTrue(Source.Write(EventSource(TEXT("ARuntimeWorldActor"), TEXT("AActor")))));
		FAngelscriptEngine Runtime; Runtime.Start(Source.Request()); ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		FRuntimeWorldFixture Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
		auto* Class = Cast<UASClass>(Runtime.FindScriptClass(TEXT("ARuntimeWorldActor"))); ASSERT_THAT(IsNotNull(Class));
		AActor* Actor = SpawnRuntimeActor(Fixture.World, Class); ASSERT_THAT(IsNotNull(Actor)); Fixture.Begin(); Fixture.Tick();
		const int32 Before = ReadWorldInt(Actor, TEXT("TickCount")); Runtime.Stop();
		ASSERT_THAT(IsNull(Class->ScriptTypePtr)); ASSERT_THAT(IsNull(Class->OwnerScriptEngine));
		Fixture.Tick(); ASSERT_THAT(AreEqual(Before, ReadWorldInt(Actor, TEXT("TickCount")))); ASSERT_THAT(IsTrue(IsValid(Actor)));
		ASSERT_THAT(IsTrue(Actor->Destroy())); ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}
	void ScriptSpawnActorAndCurrentWorldUseTheReceiversWorld()
	{
		FRuntimeWorldSource Source;
		ASSERT_THAT(IsTrue(Source.Write(TEXT(
			"class ARuntimeWorldFactory : AActor\n{\n"
			" UFUNCTION() AActor SpawnChild(const TSubclassOf<AActor>& Class) { return SpawnActor(Class); }\n"
			" UFUNCTION() UWorld ReadWorld() { return GetCurrentWorld(); }\n}\n"))));
		FAngelscriptEngine Runtime; Runtime.Start(Source.Request()); ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		FRuntimeWorldFixture Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
		AActor* Factory = SpawnRuntimeActor(Fixture.World, Runtime.FindScriptClass(TEXT("ARuntimeWorldFactory"))); ASSERT_THAT(IsNotNull(Factory));
		UFunction* Spawn = Factory->FindFunction(TEXT("SpawnChild")); UFunction* Read = Factory->FindFunction(TEXT("ReadWorld")); ASSERT_THAT(IsNotNull(Spawn)); ASSERT_THAT(IsNotNull(Read));
		struct { TSubclassOf<AActor> Class; AActor* ReturnValue = nullptr; } Parameters{AActor::StaticClass()};
		Factory->ProcessEvent(Spawn, &Parameters); ASSERT_THAT(IsNotNull(Parameters.ReturnValue)); ASSERT_THAT(IsTrue(Parameters.ReturnValue->GetWorld() == Fixture.World));
		struct { UWorld* ReturnValue = nullptr; } WorldResult;
		Factory->ProcessEvent(Read, &WorldResult); ASSERT_THAT(IsTrue(WorldResult.ReturnValue == Fixture.World));
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}
};

TEST_CASE("AngelscriptBind.Game.WorldLifecycle.NativeFixtureRunsARealGameWorldWithoutScriptRuntime", "[Game][WorldLifecycle]")
{
	FBindFixture_RuntimeWorldLifecycleTests_WorldLifecycle_0 FixtureInstance;
	FixtureInstance.NativeFixtureRunsARealGameWorldWithoutScriptRuntime();
}
TEST_CASE("AngelscriptBind.Game.WorldLifecycle.ScriptActorPublishesAndConstructsInARealWorld", "[Game][WorldLifecycle]")
{
	FBindFixture_RuntimeWorldLifecycleTests_WorldLifecycle_0 FixtureInstance;
	FixtureInstance.ScriptActorPublishesAndConstructsInARealWorld();
}
TEST_CASE("AngelscriptBind.Game.WorldLifecycle.FStringInterpolationAndFNameLiteralRuntimeValues", "[Game][WorldLifecycle]")
{
	FBindFixture_RuntimeWorldLifecycleTests_WorldLifecycle_0 FixtureInstance;
	FixtureInstance.FStringInterpolationAndFNameLiteralRuntimeValues();
}
TEST_CASE("AngelscriptBind.Game.WorldLifecycle.WorldDispatchesScriptActorBeginTickAndEnd", "[Game][WorldLifecycle]")
{
	FBindFixture_RuntimeWorldLifecycleTests_WorldLifecycle_0 FixtureInstance;
	FixtureInstance.WorldDispatchesScriptActorBeginTickAndEnd();
}
TEST_CASE("AngelscriptBind.Game.WorldLifecycle.DefaultRootComponentSurvivesScriptConstructionAndRegistration", "[Game][WorldLifecycle]")
{
	FBindFixture_RuntimeWorldLifecycleTests_WorldLifecycle_0 FixtureInstance;
	FixtureInstance.DefaultRootComponentSurvivesScriptConstructionAndRegistration();
}
TEST_CASE("AngelscriptBind.Game.WorldLifecycle.RegisteredScriptComponentReceivesItsOwnerWorldLifecycle", "[Game][WorldLifecycle]")
{
	FBindFixture_RuntimeWorldLifecycleTests_WorldLifecycle_0 FixtureInstance;
	FixtureInstance.RegisteredScriptComponentReceivesItsOwnerWorldLifecycle();
}
TEST_CASE("AngelscriptBind.Game.WorldLifecycle.EndingOneWorldLeavesTheOtherWorldScriptActorRunning", "[Game][WorldLifecycle]")
{
	FBindFixture_RuntimeWorldLifecycleTests_WorldLifecycle_0 FixtureInstance;
	FixtureInstance.EndingOneWorldLeavesTheOtherWorldScriptActorRunning();
}
TEST_CASE("AngelscriptBind.Game.WorldLifecycle.StopRetiresActorCallbackRoutesWhileTheNativeWorldRemainsAlive", "[Game][WorldLifecycle]")
{
	FBindFixture_RuntimeWorldLifecycleTests_WorldLifecycle_0 FixtureInstance;
	FixtureInstance.StopRetiresActorCallbackRoutesWhileTheNativeWorldRemainsAlive();
}
TEST_CASE("AngelscriptBind.Game.WorldLifecycle.ScriptSpawnActorAndCurrentWorldUseTheReceiversWorld", "[Game][WorldLifecycle]")
{
	FBindFixture_RuntimeWorldLifecycleTests_WorldLifecycle_0 FixtureInstance;
	FixtureInstance.ScriptSpawnActorAndCurrentWorldUseTheReceiversWorld();
}



struct FBindFixture_RuntimeWorldLifecycleTests_NativeWorldBindings_1 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using NativeWorldBindings = FBindFixture_RuntimeWorldLifecycleTests_NativeWorldBindings_1;

	void ScriptSpawnsIntoEachExplicitWorldWithNativeSpawnParameters()
	{
		FRuntimeWorldSource Source;
		ASSERT_THAT(IsTrue(Source.Write(TEXT(
			"class URuntimeNativeWorldFactory\n{\n"
			" UFUNCTION() AActor Create(UWorld World, const TSubclassOf<AActor>& Class, AActor Owner)\n {\n"
			"  FActorSpawnParameters Parameters;\n"
			"  Parameters.SetOwner(Owner);\n"
			"  Parameters.SetSpawnCollisionHandlingOverride(ESpawnActorCollisionHandlingMethod::AlwaysSpawn);\n"
			"  return World.SpawnActor(Class, FTransform::Identity, Parameters);\n }\n}\n"))));
		FAngelscriptEngine Runtime; Runtime.Start(Source.Request()); ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeNativeWorldFactory")); ASSERT_THAT(IsNotNull(Class));
		TStrongObjectPtr<UObject> Factory(NewObject<UObject>(GetTransientPackage(), Class));
		UFunction* Create = Factory->FindFunction(TEXT("Create")); ASSERT_THAT(IsNotNull(Create));
		FRuntimeWorldFixture First, Second; ASSERT_THAT(IsTrue(First.Create())); ASSERT_THAT(IsTrue(Second.Create()));
		for (UWorld* World : {First.World, Second.World})
		{
			AActor* Owner = World->SpawnActor<AActor>(); ASSERT_THAT(IsNotNull(Owner));
			struct FParameters { UWorld* World; TSubclassOf<AActor> Class; AActor* Owner; AActor* ReturnValue = nullptr; } Parameters{World, AActor::StaticClass(), Owner};
			Factory->ProcessEvent(Create, &Parameters); ASSERT_THAT(IsNotNull(Parameters.ReturnValue));
			ASSERT_THAT(IsTrue(Parameters.ReturnValue->GetClass() == AActor::StaticClass()));
			ASSERT_THAT(IsTrue(Parameters.ReturnValue->GetWorld() == World));
			ASSERT_THAT(IsTrue(Parameters.ReturnValue->GetOwner() == Owner));
			ASSERT_THAT(IsTrue(Parameters.ReturnValue->GetActorTransform().Equals(FTransform::Identity)));
			ASSERT_THAT(IsTrue(Parameters.ReturnValue->Destroy()));
		}
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}
	void ScriptWorldQueriesReadTheRealNativeWorld()
	{
		FRuntimeWorldSource Source;
		ASSERT_THAT(IsTrue(Source.Write(TEXT(
			"class URuntimeNativeWorldQueries\n{\n"
			" UFUNCTION() bool IsGame(UWorld World) { return World.IsGameWorld(); }\n"
			" UFUNCTION() float64 ReadTime(UWorld World) { return World.GetTimeSeconds(); }\n"
			" UFUNCTION() ULevel ReadLevel(UWorld World) { return World.GetPersistentLevel(); }\n}\n"))));
		FAngelscriptEngine Runtime; Runtime.Start(Source.Request()); ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeNativeWorldQueries")); ASSERT_THAT(IsNotNull(Class));
		TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
		UFunction* IsGame = Object->FindFunction(TEXT("IsGame")); UFunction* ReadTime = Object->FindFunction(TEXT("ReadTime"));
		UFunction* ReadLevel = Object->FindFunction(TEXT("ReadLevel"));
		ASSERT_THAT(IsNotNull(IsGame)); ASSERT_THAT(IsNotNull(ReadTime)); ASSERT_THAT(IsNotNull(ReadLevel));
		FRuntimeWorldFixture Fixture; ASSERT_THAT(IsTrue(Fixture.Create())); Fixture.Begin();
		struct FBoolParameters { UWorld* World; bool ReturnValue = false; } Game{Fixture.World};
		Object->ProcessEvent(IsGame, &Game); ASSERT_THAT(IsTrue(Game.ReturnValue));
		struct FLevelParameters { UWorld* World; ULevel* ReturnValue = nullptr; } Level{Fixture.World};
		Object->ProcessEvent(ReadLevel, &Level); ASSERT_THAT(IsTrue(Level.ReturnValue == Fixture.World->PersistentLevel));
		struct FTimeParameters { UWorld* World; double ReturnValue = -1000.0; } Time{Fixture.World};
		Object->ProcessEvent(ReadTime, &Time); ASSERT_THAT(IsTrue(Fixture.World->GetTimeSeconds() == Time.ReturnValue));
		const double Before = Time.ReturnValue; Fixture.Tick(); Time.ReturnValue = -1000.0;
		Object->ProcessEvent(ReadTime, &Time); ASSERT_THAT(IsTrue(Fixture.World->GetTimeSeconds() == Time.ReturnValue));
		ASSERT_THAT(IsTrue(Time.ReturnValue > Before));
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}
};

TEST_CASE("AngelscriptBind.Game.NativeWorldBindings.ScriptSpawnsIntoEachExplicitWorldWithNativeSpawnParameters", "[Game][NativeWorldBindings]")
{
	FBindFixture_RuntimeWorldLifecycleTests_NativeWorldBindings_1 FixtureInstance;
	FixtureInstance.ScriptSpawnsIntoEachExplicitWorldWithNativeSpawnParameters();
}
TEST_CASE("AngelscriptBind.Game.NativeWorldBindings.ScriptWorldQueriesReadTheRealNativeWorld", "[Game][NativeWorldBindings]")
{
	FBindFixture_RuntimeWorldLifecycleTests_NativeWorldBindings_1 FixtureInstance;
	FixtureInstance.ScriptWorldQueriesReadTheRealNativeWorld();
}



namespace
{
    struct FComponentHelperFixture
    {
        FRuntimeWorldSource Source;
        FAngelscriptEngine Runtime;
        FRuntimeWorldFixture World;
        TStrongObjectPtr<UObject> Operations;
        AActor* Owner = nullptr;
        bool Create(bool bWithTypedGather = false)
        {
            FString Code = EventSource(TEXT("URuntimeHelperComponent"), TEXT("UActorComponent")) + TEXT(
                "class URuntimeComponentOperations\n{\n"
                " UFUNCTION() UActorComponent Resolve(const FComponentReference& Reference, AActor Actor) { FComponentReference Copy = Reference; return Copy.GetComponent(Actor); }\n"
                " UFUNCTION() FComponentReference EchoReference(const FComponentReference& Reference) { FComponentReference Copy = Reference; return Copy; }\n"
                " UFUNCTION() UActorComponent Create(AActor Actor) { return URuntimeHelperComponent::Create(Actor, FName(\"First\")); }\n"
                " UFUNCTION() UActorComponent Find(AActor Actor) { return URuntimeHelperComponent::Get(Actor, FName(\"First\")); }\n"
                " UFUNCTION() UActorComponent Reuse(AActor Actor) { return URuntimeHelperComponent::GetOrCreate(Actor, FName(\"First\")); }\n"
                " UFUNCTION() UActorComponent Ensure(AActor Actor) { return URuntimeHelperComponent::GetOrCreate(Actor, FName(\"Second\")); }\n"
                " UFUNCTION() UActorComponent MemberCreate(AActor Actor) { return Actor.CreateComponent(URuntimeHelperComponent::StaticClass(), FName(\"First\")); }\n"
                " UFUNCTION() UActorComponent MemberFind(AActor Actor) { return Actor.GetComponent(URuntimeHelperComponent::StaticClass(), FName(\"First\")); }\n"
                " UFUNCTION() UActorComponent MemberReuse(AActor Actor) { return Actor.GetOrCreateComponent(URuntimeHelperComponent::StaticClass(), FName(\"First\")); }\n"
                " UFUNCTION() TArray<UActorComponent> GatherMembers(AActor Actor) {\n"
                "  TArray<UActorComponent> Items; Actor.GetAllComponents(URuntimeHelperComponent::StaticClass(), Items); return Items; }\n"
                "");
            if (bWithTypedGather) Code += TEXT(
                " UFUNCTION() TArray<URuntimeHelperComponent> Gather(AActor Actor) {\n"
                "  TArray<URuntimeHelperComponent> Items; Items.Add(URuntimeHelperComponent::Get(Actor, FName(\"First\")));\n"
                "  __Actor_GetAllComponentsByClass(Actor, URuntimeHelperComponent::StaticClass(), Items); return Items; }\n"
                "");
            Code += TEXT("}\n");
            if (!Source.Write(Code)) return false;
            Runtime.Start(Source.Request()); if (!Runtime.IsReady()) return false;
            UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeComponentOperations"));
            if (!Class || !World.Create()) return false;
            Operations.Reset(NewObject<UObject>(GetTransientPackage(), Class));
            Owner = World.World->SpawnActor<AActor>(); return Operations.IsValid() && Owner;
        }
        UActorComponent* Call(const TCHAR* Name)
        {
            UFunction* Function = Operations->FindFunction(Name); if (!Function) return nullptr;
            struct FParameters { AActor* Actor; UActorComponent* ReturnValue = nullptr; } Parameters{Owner};
            Operations->ProcessEvent(Function, &Parameters); return Parameters.ReturnValue;
        }
        ~FComponentHelperFixture() { Operations.Reset(); World.Destroy(); Runtime.Stop(); }
    };
}

struct FBindFixture_RuntimeWorldLifecycleTests_ComponentHelpers_2 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using ComponentHelpers = FBindFixture_RuntimeWorldLifecycleTests_ComponentHelpers_2;

    void ScriptCreatesFindsAndReusesNamedComponentsWithRealLifecycle()
    {
        FComponentHelperFixture Fixture; const bool bCreated = Fixture.Create();
        ASSERT_THAT(IsTrue(Fixture.Runtime.IsReady(), *Fixture.Runtime.GetDiagnostic())); ASSERT_THAT(IsTrue(bCreated));
        ASSERT_THAT(IsNull(Fixture.Call(TEXT("Find"))));
        UActorComponent* First = Fixture.Call(TEXT("Create")); ASSERT_THAT(IsNotNull(First));
        ASSERT_THAT(IsTrue(First->GetOwner() == Fixture.Owner)); ASSERT_THAT(IsTrue(First->GetWorld() == Fixture.World.World));
        ASSERT_THAT(AreEqual(FName(TEXT("First")), First->GetFName())); ASSERT_THAT(IsTrue(First->IsRegistered()));
        ASSERT_THAT(IsTrue(First == Fixture.Call(TEXT("Find")))); ASSERT_THAT(IsTrue(First == Fixture.Call(TEXT("Reuse"))));
        UActorComponent* Second = Fixture.Call(TEXT("Ensure")); ASSERT_THAT(IsNotNull(Second)); ASSERT_THAT(IsTrue(First != Second));
        ASSERT_THAT(AreEqual(FName(TEXT("Second")), Second->GetFName())); ASSERT_THAT(IsTrue(Second == Fixture.Call(TEXT("Ensure"))));
        ASSERT_THAT(AreEqual(2, Fixture.Owner->GetComponents().Num()));
        Fixture.World.Begin(); ASSERT_THAT(AreEqual(1, ReadWorldInt(First, TEXT("BeginCount")))); ASSERT_THAT(AreEqual(1, ReadWorldInt(Second, TEXT("BeginCount"))));
        Fixture.World.Tick(); ASSERT_THAT(IsTrue(ReadWorldInt(First, TEXT("TickCount")) > 0)); ASSERT_THAT(IsTrue(ReadWorldInt(Second, TEXT("TickCount")) > 0));
        First->DestroyComponent(); ASSERT_THAT(AreEqual(1, ReadWorldInt(First, TEXT("EndCount"))));
        ASSERT_THAT(AreEqual(0, ReadWorldInt(Second, TEXT("EndCount")))); Fixture.World.End(); ASSERT_THAT(AreEqual(1, ReadWorldInt(Second, TEXT("EndCount"))));
    }
    void ScriptEnumeratesTypedComponentsAndPreservesExistingArrayEntries()
    {
        FComponentHelperFixture Fixture; const bool bCreated = Fixture.Create(true);
        ASSERT_THAT(IsTrue(Fixture.Runtime.IsReady(), *Fixture.Runtime.GetDiagnostic())); ASSERT_THAT(IsTrue(bCreated));
        UActorComponent* First = Fixture.Call(TEXT("Create")); UActorComponent* Second = Fixture.Call(TEXT("Ensure"));
        ASSERT_THAT(IsNotNull(First)); ASSERT_THAT(IsNotNull(Second));
        UFunction* Gather = Fixture.Operations->FindFunction(TEXT("Gather")); ASSERT_THAT(IsNotNull(Gather));
        struct FParameters { AActor* Actor; TArray<UActorComponent*> ReturnValue; } Parameters{Fixture.Owner};
        Fixture.Operations->ProcessEvent(Gather, &Parameters);
        ASSERT_THAT(AreEqual(3, Parameters.ReturnValue.Num())); ASSERT_THAT(IsTrue(Parameters.ReturnValue[0] == First));
        Parameters.ReturnValue.RemoveAt(0); ASSERT_THAT(IsTrue(Parameters.ReturnValue.Contains(First))); ASSERT_THAT(IsTrue(Parameters.ReturnValue.Contains(Second)));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("URuntimeHelperComponent")); ASSERT_THAT(IsNotNull(Class));
        for (UActorComponent* Component : Parameters.ReturnValue) { ASSERT_THAT(IsTrue(Component->IsA(Class))); }
    }
    void ReflectedComponentReferencesCopyAndResolveThroughProcessEvent()
    {
        FComponentHelperFixture Fixture; const bool bCreated = Fixture.Create();
        ASSERT_THAT(IsTrue(Fixture.Runtime.IsReady(), *Fixture.Runtime.GetDiagnostic())); ASSERT_THAT(IsTrue(bCreated));
        UActorComponent* Component = Fixture.Call(TEXT("Create")); ASSERT_THAT(IsNotNull(Component));
        FComponentReference Reference; Reference.OverrideComponent = Component; Reference.OtherActor = Fixture.Owner;
        Reference.PathToComponent = TEXT("A nontrivial string retained independently by the reflected struct copy");
        UFunction* Resolve = Fixture.Operations->FindFunction(TEXT("Resolve")); ASSERT_THAT(IsNotNull(Resolve));
        struct FResolveParameters { FComponentReference Reference; AActor* Actor; UActorComponent* ReturnValue = nullptr; } ResolveParameters{Reference, Fixture.Owner};
        Fixture.Operations->ProcessEvent(Resolve, &ResolveParameters); ASSERT_THAT(IsTrue(ResolveParameters.ReturnValue == Component));
        UFunction* Echo = Fixture.Operations->FindFunction(TEXT("EchoReference")); ASSERT_THAT(IsNotNull(Echo));
        struct FEchoParameters { FComponentReference Reference; FComponentReference ReturnValue; } EchoParameters{Reference};
        Fixture.Operations->ProcessEvent(Echo, &EchoParameters); ASSERT_THAT(IsTrue(EchoParameters.ReturnValue == Reference));
        EchoParameters.ReturnValue.PathToComponent = TEXT("Changed copy");
        ASSERT_THAT(AreEqual(Reference.PathToComponent, EchoParameters.Reference.PathToComponent));
        ASSERT_THAT(IsTrue(EchoParameters.ReturnValue.OverrideComponent.Get() == Component));
    }
    void ActorMemberHelpersCreateFindReuseAndEnumerateComponents()
    {
        FComponentHelperFixture Fixture; const bool bCreated = Fixture.Create();
        ASSERT_THAT(IsTrue(Fixture.Runtime.IsReady(), *Fixture.Runtime.GetDiagnostic())); ASSERT_THAT(IsTrue(bCreated));
        UActorComponent* First = Fixture.Call(TEXT("MemberCreate")); ASSERT_THAT(IsNotNull(First));
        ASSERT_THAT(IsTrue(First->GetOwner() == Fixture.Owner)); ASSERT_THAT(IsTrue(First->IsRegistered()));
        ASSERT_THAT(IsTrue(First == Fixture.Call(TEXT("MemberFind")))); ASSERT_THAT(IsTrue(First == Fixture.Call(TEXT("MemberReuse"))));
        UFunction* Gather = Fixture.Operations->FindFunction(TEXT("GatherMembers")); ASSERT_THAT(IsNotNull(Gather));
        struct FParameters { AActor* Actor; TArray<UActorComponent*> ReturnValue; } Parameters{Fixture.Owner};
        Fixture.Operations->ProcessEvent(Gather, &Parameters);
        ASSERT_THAT(AreEqual(1, Parameters.ReturnValue.Num())); ASSERT_THAT(IsTrue(Parameters.ReturnValue[0] == First));
    }
};

TEST_CASE("AngelscriptBind.Game.ComponentHelpers.ScriptCreatesFindsAndReusesNamedComponentsWithRealLifecycle", "[Game][ComponentHelpers]")
{
	FBindFixture_RuntimeWorldLifecycleTests_ComponentHelpers_2 FixtureInstance;
	FixtureInstance.ScriptCreatesFindsAndReusesNamedComponentsWithRealLifecycle();
}
TEST_CASE("AngelscriptBind.Game.ComponentHelpers.ScriptEnumeratesTypedComponentsAndPreservesExistingArrayEntries", "[Game][ComponentHelpers]")
{
	FBindFixture_RuntimeWorldLifecycleTests_ComponentHelpers_2 FixtureInstance;
	FixtureInstance.ScriptEnumeratesTypedComponentsAndPreservesExistingArrayEntries();
}
TEST_CASE("AngelscriptBind.Game.ComponentHelpers.ReflectedComponentReferencesCopyAndResolveThroughProcessEvent", "[Game][ComponentHelpers]")
{
	FBindFixture_RuntimeWorldLifecycleTests_ComponentHelpers_2 FixtureInstance;
	FixtureInstance.ReflectedComponentReferencesCopyAndResolveThroughProcessEvent();
}
TEST_CASE("AngelscriptBind.Game.ComponentHelpers.ActorMemberHelpersCreateFindReuseAndEnumerateComponents", "[Game][ComponentHelpers]")
{
	FBindFixture_RuntimeWorldLifecycleTests_ComponentHelpers_2 FixtureInstance;
	FixtureInstance.ActorMemberHelpersCreateFindReuseAndEnumerateComponents();
}


namespace
{
    struct FNativeTypeHelperFixture
    {
        FRuntimeWorldSource Source;
        FAngelscriptEngine Runtime;
        FRuntimeWorldFixture World;
        TStrongObjectPtr<UActorComponent> Operations;
        AActor* Owner = nullptr;
        bool Create(const FString& Methods, const FString& Declarations = FString())
        {
            if (!Source.Write(Declarations + TEXT("class URuntimeNativeHelpers : UActorComponent {\n") + Methods + TEXT("}\n"))) return false;
            Runtime.Start(Source.Request()); if (!Runtime.IsReady()) return false;
            UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeNativeHelpers"));
            if (!Class || !World.Create()) return false;
            Owner = World.World->SpawnActor<AActor>(); if (!Owner) return false;
            Operations.Reset(NewObject<UActorComponent>(Owner, Class));
            Owner->AddInstanceComponent(Operations.Get()); Operations->RegisterComponent();
            return Operations.IsValid() && Operations->GetWorld() == World.World;
        }
        UActorComponent* CallComponent(const TCHAR* Name)
        {
            UFunction* Function = Operations->FindFunction(Name); if (!Function) return nullptr;
            struct FParameters { AActor* Actor; UActorComponent* ReturnValue = nullptr; } Parameters{Owner};
            Operations->ProcessEvent(Function, &Parameters); return Parameters.ReturnValue;
        }
        ~FNativeTypeHelperFixture() { Operations.Reset(); World.Destroy(); Runtime.Stop(); }
    };
}

struct FBindFixture_RuntimeWorldLifecycleTests_NativeTypeHelpers_3 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using NativeTypeHelpers = FBindFixture_RuntimeWorldLifecycleTests_NativeTypeHelpers_3;

    void NativeComponentClassCreatesFindsAndReusesNamedComponents()
    {
        FNativeTypeHelperFixture Fixture;
        const bool bCreated = Fixture.Create(TEXT(
            " UFUNCTION() USceneComponent Find(AActor Actor) { return USceneComponent::Get(Actor, FName(\"NativeFirst\")); }\n"
            " UFUNCTION() USceneComponent Create(AActor Actor) { return USceneComponent::Create(Actor, FName(\"NativeFirst\")); }\n"
            " UFUNCTION() USceneComponent Reuse(AActor Actor) { return USceneComponent::GetOrCreate(Actor, FName(\"NativeFirst\")); }\n"
            " UFUNCTION() USceneComponent Ensure(AActor Actor) { return USceneComponent::GetOrCreate(Actor, FName(\"NativeSecond\")); }\n"
            " UFUNCTION() USceneComponent FindDefault(AActor Actor) { return USceneComponent::Get(Actor); }\n"));
        ASSERT_THAT(IsTrue(Fixture.Runtime.IsReady(), *Fixture.Runtime.GetDiagnostic())); ASSERT_THAT(IsTrue(bCreated));
        ASSERT_THAT(IsNull(Fixture.CallComponent(TEXT("Find"))));
        UActorComponent* First = Fixture.CallComponent(TEXT("Create")); ASSERT_THAT(IsNotNull(First));
        ASSERT_THAT(IsTrue(First->GetClass() == USceneComponent::StaticClass()));
        ASSERT_THAT(IsTrue(First->GetOwner() == Fixture.Owner)); ASSERT_THAT(IsTrue(First->GetWorld() == Fixture.World.World));
        ASSERT_THAT(IsTrue(First->IsRegistered())); ASSERT_THAT(AreEqual(FName(TEXT("NativeFirst")), First->GetFName()));
        ASSERT_THAT(IsTrue(First == Fixture.CallComponent(TEXT("Find")))); ASSERT_THAT(IsTrue(First == Fixture.CallComponent(TEXT("Reuse"))));
        ASSERT_THAT(IsTrue(First == Fixture.CallComponent(TEXT("FindDefault"))));
        UActorComponent* Second = Fixture.CallComponent(TEXT("Ensure")); ASSERT_THAT(IsNotNull(Second));
        ASSERT_THAT(IsTrue(First != Second)); ASSERT_THAT(IsTrue(Second == Fixture.CallComponent(TEXT("Ensure"))));
        ASSERT_THAT(AreEqual(FName(TEXT("NativeSecond")), Second->GetFName()));
        Fixture.World.Begin(); ASSERT_THAT(IsTrue(First->HasBegunPlay())); ASSERT_THAT(IsTrue(Second->HasBegunPlay()));
        First->DestroyComponent(); ASSERT_THAT(IsNull(Fixture.CallComponent(TEXT("Find"))));
        ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
    }
    void AdditionalNativeComponentClassRetainsItsOwnBinding()
    {
        FNativeTypeHelperFixture Fixture;
        const bool bCreated = Fixture.Create(TEXT(
            " UFUNCTION() UStaticMeshComponent Find(AActor Actor) { return UStaticMeshComponent::Get(Actor, FName(\"NativeMesh\")); }\n"
            " UFUNCTION() UStaticMeshComponent Create(AActor Actor) { return UStaticMeshComponent::Create(Actor, FName(\"NativeMesh\")); }\n"));
        ASSERT_THAT(IsTrue(Fixture.Runtime.IsReady(), *Fixture.Runtime.GetDiagnostic())); ASSERT_THAT(IsTrue(bCreated));
        ASSERT_THAT(IsNull(Fixture.CallComponent(TEXT("Find"))));
        UActorComponent* Component = Fixture.CallComponent(TEXT("Create")); ASSERT_THAT(IsNotNull(Component));
        ASSERT_THAT(IsTrue(Component->GetClass() == UStaticMeshComponent::StaticClass()));
        ASSERT_THAT(IsTrue(Component->GetWorld() == Fixture.World.World));
        ASSERT_THAT(IsTrue(Component->GetOwner() == Fixture.Owner)); ASSERT_THAT(IsTrue(Component->IsRegistered()));
        ASSERT_THAT(IsTrue(Component == Fixture.CallComponent(TEXT("Find"))));
        ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
    }
    void NativeActorClassSpawnOverloadsUseReceiverWorld()
    {
        FNativeTypeHelperFixture Fixture;
        const bool bCreated = Fixture.Create(TEXT(
            " UFUNCTION() AActor SpawnAt(const FVector& Location, const FRotator& Rotation, ULevel Level) { return AStaticMeshActor::Spawn(Location, Rotation, FName(\"NativePosition\"), Level); }\n"
            " UFUNCTION() AActor SpawnWithParameters(const FTransform& Transform, AActor Owner, ULevel Level) { FActorSpawnParameters Parameters; Parameters.Name = FName(\"NativeTransform\"); Parameters.SetOwner(Owner); Parameters.SetOverrideLevel(Level); Parameters.SetSpawnCollisionHandlingOverride(ESpawnActorCollisionHandlingMethod::AlwaysSpawn); return AStaticMeshActor::Spawn(Transform, Parameters); }\n"));
        ASSERT_THAT(IsTrue(Fixture.Runtime.IsReady(), *Fixture.Runtime.GetDiagnostic())); ASSERT_THAT(IsTrue(bCreated));
        UFunction* SpawnAt = Fixture.Operations->FindFunction(TEXT("SpawnAt")); ASSERT_THAT(IsNotNull(SpawnAt));
        struct FPositionParameters { FVector Location; FRotator Rotation; ULevel* Level; AActor* ReturnValue = nullptr; } Position{FVector(123.0, -45.0, 67.0), FRotator(12.0, 34.0, 56.0), Fixture.World.World->PersistentLevel};
        Fixture.Operations->ProcessEvent(SpawnAt, &Position); ASSERT_THAT(IsNotNull(Position.ReturnValue));
        ASSERT_THAT(IsTrue(Position.ReturnValue->GetClass() == AStaticMeshActor::StaticClass()));
        ASSERT_THAT(IsTrue(Position.ReturnValue->GetWorld() == Fixture.World.World));
        ASSERT_THAT(IsNotNull(Position.ReturnValue->GetRootComponent()));
        ASSERT_THAT(IsTrue(Position.ReturnValue->GetActorLocation().Equals(Position.Location)));
        ASSERT_THAT(IsTrue(Position.ReturnValue->GetActorRotation().Equals(Position.Rotation)));
        ASSERT_THAT(AreEqual(FName(TEXT("NativePosition")), Position.ReturnValue->GetFName()));
        UFunction* SpawnWithParameters = Fixture.Operations->FindFunction(TEXT("SpawnWithParameters")); ASSERT_THAT(IsNotNull(SpawnWithParameters));
        struct FTransformParameters { FTransform Transform; AActor* Owner; ULevel* Level; AActor* ReturnValue = nullptr; } Transform{FTransform(FRotator(5.0, 15.0, 25.0), FVector(-11.0, 22.0, 33.0), FVector(2.0, 3.0, 4.0)), Fixture.Owner, Fixture.World.World->PersistentLevel};
        Fixture.Operations->ProcessEvent(SpawnWithParameters, &Transform); ASSERT_THAT(IsNotNull(Transform.ReturnValue));
        ASSERT_THAT(IsTrue(Transform.ReturnValue->GetWorld() == Fixture.World.World));
        ASSERT_THAT(IsTrue(Transform.ReturnValue->GetOwner() == Fixture.Owner));
        ASSERT_THAT(IsTrue(Transform.ReturnValue->GetActorTransform().Equals(Transform.Transform)));
        ASSERT_THAT(AreEqual(FName(TEXT("NativeTransform")), Transform.ReturnValue->GetFName()));
        ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
    }
    void NativeActorClassSpawnSuppliesDefaultArguments()
    {
        FNativeTypeHelperFixture Fixture;
        const bool bCreated = Fixture.Create(TEXT(" UFUNCTION() AActor SpawnDefault() { return AActor::Spawn(); }\n"));
        ASSERT_THAT(IsTrue(Fixture.Runtime.IsReady(), *Fixture.Runtime.GetDiagnostic())); ASSERT_THAT(IsTrue(bCreated));
        UFunction* Function = Fixture.Operations->FindFunction(TEXT("SpawnDefault")); ASSERT_THAT(IsNotNull(Function));
        struct FParameters { AActor* ReturnValue = nullptr; } Parameters;
        Fixture.Operations->ProcessEvent(Function, &Parameters); ASSERT_THAT(IsNotNull(Parameters.ReturnValue));
        ASSERT_THAT(IsTrue(Parameters.ReturnValue->GetWorld() == Fixture.World.World));
        ASSERT_THAT(IsTrue(Parameters.ReturnValue->GetActorLocation().Equals(FVector::ZeroVector)));
        ASSERT_THAT(IsTrue(Parameters.ReturnValue->GetActorRotation().Equals(FRotator::ZeroRotator)));
        ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
    }
};

TEST_CASE("AngelscriptBind.Game.NativeTypeHelpers.NativeComponentClassCreatesFindsAndReusesNamedComponents", "[Game][NativeTypeHelpers]")
{
	FBindFixture_RuntimeWorldLifecycleTests_NativeTypeHelpers_3 FixtureInstance;
	FixtureInstance.NativeComponentClassCreatesFindsAndReusesNamedComponents();
}
TEST_CASE("AngelscriptBind.Game.NativeTypeHelpers.AdditionalNativeComponentClassRetainsItsOwnBinding", "[Game][NativeTypeHelpers]")
{
	FBindFixture_RuntimeWorldLifecycleTests_NativeTypeHelpers_3 FixtureInstance;
	FixtureInstance.AdditionalNativeComponentClassRetainsItsOwnBinding();
}
TEST_CASE("AngelscriptBind.Game.NativeTypeHelpers.NativeActorClassSpawnOverloadsUseReceiverWorld", "[Game][NativeTypeHelpers]")
{
	FBindFixture_RuntimeWorldLifecycleTests_NativeTypeHelpers_3 FixtureInstance;
	FixtureInstance.NativeActorClassSpawnOverloadsUseReceiverWorld();
}
TEST_CASE("AngelscriptBind.Game.NativeTypeHelpers.NativeActorClassSpawnSuppliesDefaultArguments", "[Game][NativeTypeHelpers]")
{
	FBindFixture_RuntimeWorldLifecycleTests_NativeTypeHelpers_3 FixtureInstance;
	FixtureInstance.NativeActorClassSpawnSuppliesDefaultArguments();
}


namespace
{
    UActorComponent* AddQueryComponent(AActor* Owner, UClass* Class, const TCHAR* Name)
    {
        UActorComponent* Component = NewObject<UActorComponent>(Owner, Class, FName(Name));
        Owner->AddInstanceComponent(Component); Component->RegisterComponent(); return Component;
    }
    void ExpectQueryActorContext(FAutomationTestBase* Runner, const FNativeTypeHelperFixture& Fixture)
    {
        const FString Outer = Fixture.Owner->GetLevel() && Fixture.Owner->GetLevel()->GetOuter()
            ? TEXT(" in ") + Fixture.Owner->GetLevel()->GetOuter()->GetName() : FString();
    #if WITH_EDITOR
        const FString Context = FString::Printf(TEXT("Angelscript:     (Actor: %s (Label: %s)%s)"), *Fixture.Owner->GetName(), *Fixture.Owner->GetActorLabel(), *Outer);
    #else
        const FString Context = FString::Printf(TEXT("Angelscript:     (Actor: %s%s)"), *Fixture.Owner->GetName(), *Outer);
    #endif
        Runner->AddExpectedError(Context, EAutomationExpectedErrorFlags::Exact, 1, false);
    }
}

struct FBindFixture_RuntimeWorldLifecycleTests_NativeArrayQueries_4 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using NativeArrayQueries = FBindFixture_RuntimeWorldLifecycleTests_NativeArrayQueries_4;

    void ComponentQueryInfersElementClassAndAppends()
    {
        FNativeTypeHelperFixture Fixture;
        const bool bCreated = Fixture.Create(TEXT(" UFUNCTION() TArray<USceneComponent> Gather(AActor Actor, USceneComponent Existing) { TArray<USceneComponent> Items; Items.Add(Existing); Actor.GetComponentsByClass(Items); return Items; }\n"));
        ASSERT_THAT(IsTrue(Fixture.Runtime.IsReady(), *Fixture.Runtime.GetDiagnostic())); ASSERT_THAT(IsTrue(bCreated));
        UActorComponent* First = AddQueryComponent(Fixture.Owner, USceneComponent::StaticClass(), TEXT("Scene"));
        UActorComponent* Second = AddQueryComponent(Fixture.Owner, UStaticMeshComponent::StaticClass(), TEXT("Mesh"));
        UFunction* Function = Fixture.Operations->FindFunction(TEXT("Gather")); ASSERT_THAT(IsNotNull(Function));
        struct FParameters { AActor* Actor; UObject* Existing; TArray<UObject*> ReturnValue; } Parameters{Fixture.Owner, First};
        Fixture.Operations->ProcessEvent(Function, &Parameters);
        ASSERT_THAT(AreEqual(3, Parameters.ReturnValue.Num())); ASSERT_THAT(IsTrue(Parameters.ReturnValue[0] == First));
        ASSERT_THAT(AreEqual(2, Parameters.ReturnValue.FilterByPredicate([First](UObject* Item){return Item == First;}).Num()));
        ASSERT_THAT(IsTrue(Parameters.ReturnValue.Contains(Second))); ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
    }
    void ComponentQueryExplicitClassFiltersWithinArrayBase()
    {
        FNativeTypeHelperFixture Fixture;
        const bool bCreated = Fixture.Create(TEXT(" UFUNCTION() TArray<USceneComponent> Gather(AActor Actor, USceneComponent Existing) { TArray<USceneComponent> Items; Items.Add(Existing); Actor.GetComponentsByClass(UStaticMeshComponent::StaticClass(), Items); return Items; }\n"));
        ASSERT_THAT(IsTrue(Fixture.Runtime.IsReady(), *Fixture.Runtime.GetDiagnostic())); ASSERT_THAT(IsTrue(bCreated));
        UActorComponent* First = AddQueryComponent(Fixture.Owner, USceneComponent::StaticClass(), TEXT("Scene"));
        UActorComponent* Mesh = AddQueryComponent(Fixture.Owner, UStaticMeshComponent::StaticClass(), TEXT("Mesh"));
        UFunction* Function = Fixture.Operations->FindFunction(TEXT("Gather")); ASSERT_THAT(IsNotNull(Function));
        struct FParameters { AActor* Actor; UObject* Existing; TArray<UObject*> ReturnValue; } Parameters{Fixture.Owner, First};
        Fixture.Operations->ProcessEvent(Function, &Parameters);
        ASSERT_THAT(AreEqual(2, Parameters.ReturnValue.Num())); ASSERT_THAT(IsTrue(Parameters.ReturnValue[0] == First));
        ASSERT_THAT(IsTrue(Parameters.ReturnValue[1] == Mesh)); ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
    }
    void ComponentQueryUsesCurrentScriptElementMetadata()
    {
        FNativeTypeHelperFixture Fixture;
        const bool bCreated = Fixture.Create(TEXT(" UFUNCTION() TArray<URuntimeQueryComponent> Gather(AActor Actor, URuntimeQueryComponent Existing) { TArray<URuntimeQueryComponent> Items; Items.Add(Existing); Actor.GetComponentsByClass(Items); return Items; }\n"), EventSource(TEXT("URuntimeQueryComponent"), TEXT("UActorComponent")));
        ASSERT_THAT(IsTrue(Fixture.Runtime.IsReady(), *Fixture.Runtime.GetDiagnostic())); ASSERT_THAT(IsTrue(bCreated));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("URuntimeQueryComponent")); ASSERT_THAT(IsNotNull(Class));
        UActorComponent* First = AddQueryComponent(Fixture.Owner, Class, TEXT("ScriptFirst"));
        UActorComponent* Second = AddQueryComponent(Fixture.Owner, Class, TEXT("ScriptSecond"));
        AddQueryComponent(Fixture.Owner, USceneComponent::StaticClass(), TEXT("NativeScene"));
        UFunction* Function = Fixture.Operations->FindFunction(TEXT("Gather")); ASSERT_THAT(IsNotNull(Function));
        struct FParameters { AActor* Actor; UObject* Existing; TArray<UObject*> ReturnValue; } Parameters{Fixture.Owner, First};
        Fixture.Operations->ProcessEvent(Function, &Parameters);
        ASSERT_THAT(AreEqual(3, Parameters.ReturnValue.Num())); ASSERT_THAT(IsTrue(Parameters.ReturnValue[0] == First));
        ASSERT_THAT(AreEqual(2, Parameters.ReturnValue.FilterByPredicate([First](UObject* Item){return Item == First;}).Num()));
        ASSERT_THAT(IsTrue(Parameters.ReturnValue.Contains(Second))); ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
    }
    void ActorQueryInfersClassAndRestrictsReceiverWorld()
    {
        FNativeTypeHelperFixture Fixture;
        const bool bCreated = Fixture.Create(TEXT(" UFUNCTION() TArray<AStaticMeshActor> Gather(AStaticMeshActor Existing) { TArray<AStaticMeshActor> Items; Items.Add(Existing); GetAllActorsOfClass(Items); return Items; }\n"));
        ASSERT_THAT(IsTrue(Fixture.Runtime.IsReady(), *Fixture.Runtime.GetDiagnostic())); ASSERT_THAT(IsTrue(bCreated));
        FRuntimeWorldFixture Other; ASSERT_THAT(IsTrue(Other.Create()));
        AStaticMeshActor* First = Fixture.World.World->SpawnActor<AStaticMeshActor>(); AStaticMeshActor* Second = Fixture.World.World->SpawnActor<AStaticMeshActor>();
        AStaticMeshActor* Foreign = Other.World->SpawnActor<AStaticMeshActor>(); ASSERT_THAT(IsNotNull(First)); ASSERT_THAT(IsNotNull(Second)); ASSERT_THAT(IsNotNull(Foreign));
        UFunction* Function = Fixture.Operations->FindFunction(TEXT("Gather")); ASSERT_THAT(IsNotNull(Function));
        struct FParameters { AActor* Existing; TArray<UObject*> ReturnValue; } Parameters{Foreign};
        Fixture.Operations->ProcessEvent(Function, &Parameters);
        ASSERT_THAT(AreEqual(2, Parameters.ReturnValue.Num())); ASSERT_THAT(IsTrue(Parameters.ReturnValue.Contains(First)));
        ASSERT_THAT(IsTrue(Parameters.ReturnValue.Contains(Second))); ASSERT_THAT(IsFalse(Parameters.ReturnValue.Contains(Foreign)));
        ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
    }
    void ActorQueryExplicitClassFiltersWithinArrayBase()
    {
        FNativeTypeHelperFixture Fixture;
        const bool bCreated = Fixture.Create(TEXT(" UFUNCTION() TArray<AActor> Gather() { TArray<AActor> Items; GetAllActorsOfClass(AStaticMeshActor::StaticClass(), Items); return Items; }\n"));
        ASSERT_THAT(IsTrue(Fixture.Runtime.IsReady(), *Fixture.Runtime.GetDiagnostic())); ASSERT_THAT(IsTrue(bCreated));
        AStaticMeshActor* Actor = Fixture.World.World->SpawnActor<AStaticMeshActor>(); ASSERT_THAT(IsNotNull(Actor));
        UFunction* Function = Fixture.Operations->FindFunction(TEXT("Gather")); ASSERT_THAT(IsNotNull(Function));
        struct FParameters { TArray<UObject*> ReturnValue; } Parameters;
        Fixture.Operations->ProcessEvent(Function, &Parameters);
        ASSERT_THAT(AreEqual(1, Parameters.ReturnValue.Num())); ASSERT_THAT(IsTrue(Parameters.ReturnValue[0] == Actor));
        ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
    }
    void ActorTagQueryCombinesTypeTagAndReceiverWorld()
    {
        FNativeTypeHelperFixture Fixture;
        const bool bCreated = Fixture.Create(TEXT(" UFUNCTION() TArray<AStaticMeshActor> Gather() { TArray<AStaticMeshActor> Items; GetAllActorsOfClassWithTag(FName(\"QueryTag\"), Items); return Items; }\n"));
        ASSERT_THAT(IsTrue(Fixture.Runtime.IsReady(), *Fixture.Runtime.GetDiagnostic())); ASSERT_THAT(IsTrue(bCreated));
        FRuntimeWorldFixture Other; ASSERT_THAT(IsTrue(Other.Create()));
        AStaticMeshActor* Match = Fixture.World.World->SpawnActor<AStaticMeshActor>(); AStaticMeshActor* Untagged = Fixture.World.World->SpawnActor<AStaticMeshActor>();
        AStaticMeshActor* Foreign = Other.World->SpawnActor<AStaticMeshActor>(); ASSERT_THAT(IsNotNull(Match)); ASSERT_THAT(IsNotNull(Untagged)); ASSERT_THAT(IsNotNull(Foreign));
        Match->Tags.Add(TEXT("QueryTag")); Foreign->Tags.Add(TEXT("QueryTag")); Fixture.Owner->Tags.Add(TEXT("QueryTag"));
        UFunction* Function = Fixture.Operations->FindFunction(TEXT("Gather")); ASSERT_THAT(IsNotNull(Function));
        struct FParameters { TArray<UObject*> ReturnValue; } Parameters;
        Fixture.Operations->ProcessEvent(Function, &Parameters);
        ASSERT_THAT(AreEqual(1, Parameters.ReturnValue.Num())); ASSERT_THAT(IsTrue(Parameters.ReturnValue[0] == Match));
        ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
    }
    void ComponentQueryRejectsPrimitiveArrayWithoutMutation()
    {
        FNativeTypeHelperFixture Fixture;
        const bool bCreated = Fixture.Create(TEXT(" UFUNCTION() void Reject(AActor Actor, TArray<int>& Items) { Actor.GetComponentsByClass(Items); }\n"));
        ASSERT_THAT(IsTrue(Fixture.Runtime.IsReady(), *Fixture.Runtime.GetDiagnostic())); ASSERT_THAT(IsTrue(bCreated));
        UFunction* Function = Fixture.Operations->FindFunction(TEXT("Reject")); ASSERT_THAT(IsNotNull(Function));
        TestRunner->AddExpectedError(TEXT("Angelscript: GetComponentsByClass must take a TArray of components as its out argument."), EAutomationExpectedErrorFlags::Exact, 1);
        TestRunner->AddExpectedError(TEXT("Angelscript: "), EAutomationExpectedErrorFlags::Exact, 1);
        TestRunner->AddExpectedError(TEXT("URuntimeNativeHelpers::Reject"), EAutomationExpectedErrorFlags::Contains, 1);
        ExpectQueryActorContext(TestRunner, Fixture);
        struct FParameters { AActor* Actor; TArray<int32> Items; } Parameters{Fixture.Owner, {71, 83}};
        Fixture.Operations->ProcessEvent(Function, &Parameters);
        ASSERT_THAT(AreEqual(2, Parameters.Items.Num())); ASSERT_THAT(AreEqual(71, Parameters.Items[0])); ASSERT_THAT(AreEqual(83, Parameters.Items[1]));
        ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
    }
    void ComponentQueryRejectsUnsafeClassWithoutMutation()
    {
        FNativeTypeHelperFixture Fixture;
        const bool bCreated = Fixture.Create(TEXT(" UFUNCTION() void Reject(AActor Actor, TArray<UStaticMeshComponent>& Items) { Actor.GetComponentsByClass(USceneComponent::StaticClass(), Items); }\n"));
        ASSERT_THAT(IsTrue(Fixture.Runtime.IsReady(), *Fixture.Runtime.GetDiagnostic())); ASSERT_THAT(IsTrue(bCreated));
        UActorComponent* Mesh = AddQueryComponent(Fixture.Owner, UStaticMeshComponent::StaticClass(), TEXT("Existing"));
        UFunction* Function = Fixture.Operations->FindFunction(TEXT("Reject")); ASSERT_THAT(IsNotNull(Function));
        TestRunner->AddExpectedError(TEXT("Angelscript: Class specified to GetComponentsByClass is not a child of array element class."), EAutomationExpectedErrorFlags::Exact, 1);
        TestRunner->AddExpectedError(TEXT("Angelscript: "), EAutomationExpectedErrorFlags::Exact, 1);
        TestRunner->AddExpectedError(TEXT("URuntimeNativeHelpers::Reject"), EAutomationExpectedErrorFlags::Contains, 1);
        ExpectQueryActorContext(TestRunner, Fixture);
        struct FParameters { AActor* Actor; TArray<UObject*> Items; } Parameters{Fixture.Owner, {Mesh}};
        Fixture.Operations->ProcessEvent(Function, &Parameters);
        ASSERT_THAT(AreEqual(1, Parameters.Items.Num())); ASSERT_THAT(IsTrue(Parameters.Items[0] == Mesh));
        ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
    }
    void ActorQueryRejectsUnsafeClassWithoutMutation()
    {
        FNativeTypeHelperFixture Fixture;
        const bool bCreated = Fixture.Create(TEXT(" UFUNCTION() void Reject(TArray<AStaticMeshActor>& Items) { GetAllActorsOfClass(AActor::StaticClass(), Items); }\n"));
        ASSERT_THAT(IsTrue(Fixture.Runtime.IsReady(), *Fixture.Runtime.GetDiagnostic())); ASSERT_THAT(IsTrue(bCreated));
        AStaticMeshActor* Actor = Fixture.World.World->SpawnActor<AStaticMeshActor>(); ASSERT_THAT(IsNotNull(Actor));
        UFunction* Function = Fixture.Operations->FindFunction(TEXT("Reject")); ASSERT_THAT(IsNotNull(Function));
        TestRunner->AddExpectedError(TEXT("Angelscript: Class specified to GetAllActorsOfClass is not a child of array element class."), EAutomationExpectedErrorFlags::Exact, 1);
        TestRunner->AddExpectedError(TEXT("Angelscript: "), EAutomationExpectedErrorFlags::Exact, 1);
        TestRunner->AddExpectedError(TEXT("URuntimeNativeHelpers::Reject"), EAutomationExpectedErrorFlags::Contains, 1);
        ExpectQueryActorContext(TestRunner, Fixture);
        struct FParameters { TArray<UObject*> Items; } Parameters{{Actor}};
        Fixture.Operations->ProcessEvent(Function, &Parameters);
        ASSERT_THAT(AreEqual(1, Parameters.Items.Num())); ASSERT_THAT(IsTrue(Parameters.Items[0] == Actor));
        ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
    }
};

TEST_CASE("AngelscriptBind.Game.NativeArrayQueries.ComponentQueryInfersElementClassAndAppends", "[Game][NativeArrayQueries]")
{
	FBindFixture_RuntimeWorldLifecycleTests_NativeArrayQueries_4 FixtureInstance;
	FixtureInstance.ComponentQueryInfersElementClassAndAppends();
}
TEST_CASE("AngelscriptBind.Game.NativeArrayQueries.ComponentQueryExplicitClassFiltersWithinArrayBase", "[Game][NativeArrayQueries]")
{
	FBindFixture_RuntimeWorldLifecycleTests_NativeArrayQueries_4 FixtureInstance;
	FixtureInstance.ComponentQueryExplicitClassFiltersWithinArrayBase();
}
TEST_CASE("AngelscriptBind.Game.NativeArrayQueries.ComponentQueryUsesCurrentScriptElementMetadata", "[Game][NativeArrayQueries]")
{
	FBindFixture_RuntimeWorldLifecycleTests_NativeArrayQueries_4 FixtureInstance;
	FixtureInstance.ComponentQueryUsesCurrentScriptElementMetadata();
}
TEST_CASE("AngelscriptBind.Game.NativeArrayQueries.ActorQueryInfersClassAndRestrictsReceiverWorld", "[Game][NativeArrayQueries]")
{
	FBindFixture_RuntimeWorldLifecycleTests_NativeArrayQueries_4 FixtureInstance;
	FixtureInstance.ActorQueryInfersClassAndRestrictsReceiverWorld();
}
TEST_CASE("AngelscriptBind.Game.NativeArrayQueries.ActorQueryExplicitClassFiltersWithinArrayBase", "[Game][NativeArrayQueries]")
{
	FBindFixture_RuntimeWorldLifecycleTests_NativeArrayQueries_4 FixtureInstance;
	FixtureInstance.ActorQueryExplicitClassFiltersWithinArrayBase();
}
TEST_CASE("AngelscriptBind.Game.NativeArrayQueries.ActorTagQueryCombinesTypeTagAndReceiverWorld", "[Game][NativeArrayQueries]")
{
	FBindFixture_RuntimeWorldLifecycleTests_NativeArrayQueries_4 FixtureInstance;
	FixtureInstance.ActorTagQueryCombinesTypeTagAndReceiverWorld();
}
TEST_CASE("AngelscriptBind.Game.NativeArrayQueries.ComponentQueryRejectsPrimitiveArrayWithoutMutation", "[Game][NativeArrayQueries]")
{
	FBindFixture_RuntimeWorldLifecycleTests_NativeArrayQueries_4 FixtureInstance;
	FixtureInstance.ComponentQueryRejectsPrimitiveArrayWithoutMutation();
}
TEST_CASE("AngelscriptBind.Game.NativeArrayQueries.ComponentQueryRejectsUnsafeClassWithoutMutation", "[Game][NativeArrayQueries]")
{
	FBindFixture_RuntimeWorldLifecycleTests_NativeArrayQueries_4 FixtureInstance;
	FixtureInstance.ComponentQueryRejectsUnsafeClassWithoutMutation();
}
TEST_CASE("AngelscriptBind.Game.NativeArrayQueries.ActorQueryRejectsUnsafeClassWithoutMutation", "[Game][NativeArrayQueries]")
{
	FBindFixture_RuntimeWorldLifecycleTests_NativeArrayQueries_4 FixtureInstance;
	FixtureInstance.ActorQueryRejectsUnsafeClassWithoutMutation();
}


#endif
