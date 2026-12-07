#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"

#include "Components/BoxComponent.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Core/AngelscriptEngine.h"
#include "TimerManager.h"
#include "UObject/UnrealType.h"

namespace AngelscriptBindTests::GameSmoke
{
	struct FScopedScriptRuntime
	{
		FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		FString Root = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/game-tests-migration/smoke") / Id);
		FAngelscriptEngine Runtime;

		bool Start(const FString& Source, FString& OutError)
		{
			if (!IFileManager::Get().MakeDirectory(*Root, true)
				|| !FFileHelper::SaveStringToFile(Source, *(Root / TEXT("GameSmoke.as"))))
			{
				OutError = TEXT("Failed to write GameSmoke.as");
				return false;
			}
			FAngelscriptEngineStartupRequest Req{true, true};
			Req.SourceRoots.Add(Root);
			Req.ScriptPackageName = TEXT("/Script/ASGameSmoke_") + Id;
			Runtime.Start(Req);
			OutError = Runtime.GetDiagnostic();
			return Runtime.IsReady();
		}

		~FScopedScriptRuntime()
		{
			Runtime.Stop();
			IFileManager::Get().DeleteDirectory(*Root, false, true);
		}
	};

	static int32 ReadIntProp(UObject* Obj, const TCHAR* Name)
	{
		if (!Obj) return -1;
		const FIntProperty* Prop = FindFProperty<FIntProperty>(Obj->GetClass(), FName(Name));
		return Prop ? Prop->GetPropertyValue_InContainer(Obj) : -999;
	}
}

TEST_CASE("AngelscriptBind.Game.Smoke.ActorBeginPlayTickTimerAndTrace", "[Game][Smoke]")
{
	using namespace AngelscriptBindTests;
	using namespace AngelscriptBindTests::GameSmoke;

	const FString Source = TEXT(R"AS(
UCLASS()
class ASmokeGameActor : AActor
{
	UPROPERTY()
	int BeginPlayCount = 0;

	UPROPERTY()
	int TickCount = 0;

	UPROPERTY()
	int TimerFireCount = 0;

	UPROPERTY()
	FTimerHandle SmokeHandle;

	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		BeginPlayCount += 1;
		SmokeHandle = UKismetSystemLibrary::SetTimer(this, "OnSmokeTimer", 0.05f, false);
	}

	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaSeconds)
	{
		TickCount += 1;
	}

	UFUNCTION()
	void OnSmokeTimer()
	{
		TimerFireCount += 1;
	}
}
)AS");

	FScopedScriptRuntime Script;
	FString Error;
	const bool bStarted = Script.Start(Source, Error);
	INFO("Runtime start failed: " << TCHAR_TO_UTF8(*Error));
	REQUIRE(bStarted);

	UClass* ActorClass = Script.Runtime.FindScriptClass(TEXT("ASmokeGameActor"));
	REQUIRE(ActorClass != nullptr);

	FHeadlessGameWorld GameWorld;
	const bool bWorldCreated = GameWorld.Create(TEXT("ASGameSmoke"));
	INFO("CreateWorld failed: " << TCHAR_TO_UTF8(*GameWorld.LastError));
	REQUIRE(bWorldCreated);

	AActor* Actor = GameWorld.SpawnActor(ActorClass);
	REQUIRE(Actor != nullptr);

	UWorld* World = GameWorld.GetWorld();
	REQUIRE(World != nullptr);

	GameWorld.BeginPlay();
	CHECK(ReadIntProp(Actor, TEXT("BeginPlayCount")) == 1);
	CHECK_FALSE(World->IsPaused());
	CHECK(Actor->FindFunction(TEXT("OnSmokeTimer")) != nullptr);
	const FStructProperty* HandleProp = FindFProperty<FStructProperty>(Actor->GetClass(), TEXT("SmokeHandle"));
	REQUIRE(HandleProp != nullptr);
	const FTimerHandle* HandlePtr = HandleProp->ContainerPtrToValuePtr<FTimerHandle>(Actor);
	CHECK(HandlePtr->IsValid());
	CHECK(World->GetTimerManager().TimerExists(*HandlePtr));

	// Advance 5 frames at 20ms each (100ms total > 50ms timer)
	GameWorld.Tick(0.02f, 5);
	CHECK(ReadIntProp(Actor, TEXT("TickCount")) == 5);
	CHECK_FALSE(World->GetTimerManager().TimerExists(*HandlePtr));
	CHECK(ReadIntProp(Actor, TEXT("TimerFireCount")) == 1);

	// Verify Chaos physics scene exists and supports line trace
	CHECK(World->GetPhysicsScene() != nullptr);

	FHitResult Hit;
	const bool bHit = World->LineTraceSingleByChannel(
		Hit,
		FVector(0.0, 0.0, 100.0),
		FVector(0.0, 0.0, -100.0),
		ECC_Visibility);
	CHECK_FALSE(bHit);

	GameWorld.Shutdown();
}
