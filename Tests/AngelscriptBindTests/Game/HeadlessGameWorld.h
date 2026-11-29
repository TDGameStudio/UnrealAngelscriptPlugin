#pragma once

#include "CoreMinimal.h"
#include "AI/Navigation/AvoidanceManager.h"
#include "Engine/Engine.h"
#include "Engine/GameEngine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Guid.h"
#include "Modules/ModuleManager.h"
#include "PhysicsEngine/PhysicsCollisionHandler.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"

namespace AngelscriptBindTests
{
	inline UEngine* EnsureHeadlessGameEngine()
	{
		if (!GEngine)
		{
			IConsoleManager::Get().CallAllConsoleVariableSinks();
			FModuleManager::Get().LoadModule(TEXT("Landscape"));
			UGameEngine* Engine = NewObject<UGameEngine>(GetTransientPackage(), UGameEngine::StaticClass());
			Engine->WorldSettingsClass = AWorldSettings::StaticClass();
			Engine->PhysicsCollisionHandlerClass = UPhysicsCollisionHandler::StaticClass();
			Engine->AvoidanceManagerClass = UAvoidanceManager::StaticClass();
			Engine->LocalPlayerClass = ULocalPlayer::StaticClass();
			Engine->GameViewportClientClass = UGameViewportClient::StaticClass();
			Engine->AddToRoot();
			GEngine = Engine;

			if (AWorldSettings* DefaultWS = GetMutableDefault<AWorldSettings>())
			{
				if (DefaultWS->MinUndilatedFrameTime <= 0.0f) DefaultWS->MinUndilatedFrameTime = 0.0005f;
				if (DefaultWS->MaxUndilatedFrameTime <= 0.0f) DefaultWS->MaxUndilatedFrameTime = 0.4f;
				if (DefaultWS->TimeDilation <= 0.0f) DefaultWS->TimeDilation = 1.0f;
			}
		}
		return GEngine;
	}

	inline void ShutdownHeadlessGameEngine()
	{
		if (GEngine)
		{
			GEngine->RemoveFromRoot();
			GEngine = nullptr;
		}
		CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS);
	}

	struct FHeadlessGameInstanceAccessor : public UGameInstance
	{
		void BindWorldContextAndInit(UWorld* InWorld, FWorldContext& InContext)
		{
			WorldContext = &InContext;
			InContext.OwningGameInstance = this;
			InWorld->SetGameInstance(this);
			InContext.SetCurrentWorld(InWorld);
			TGuardValue<bool> CommandletGuard(PRIVATE_GIsRunningCommandlet, true);
			Init();
		}
	};

	inline UWorld* InitializeHeadlessStandalone(
		UGameInstance* Instance,
		FName WorldName = NAME_None,
		UPackage* InWorldPackage = nullptr,
		bool bCreatePhysics = true)
	{
		UEngine* Engine = EnsureHeadlessGameEngine();
		if (!Engine || !Instance)
		{
			return nullptr;
		}
		if (WorldName.IsNone())
		{
			WorldName = FName(*FString::Printf(TEXT("ASHeadlessWorld_%s"), *FGuid::NewGuid().ToString(EGuidFormats::Digits)));
		}
		FWorldContext& WorldContext = Engine->CreateNewWorldContext(EWorldType::Game);
		WorldContext.OwningGameInstance = Instance;

		UWorld::InitializationValues IVS;
		IVS.InitializeScenes(false);
		IVS.AllowAudioPlayback(false);
		IVS.RequiresHitProxies(false);
		IVS.CreatePhysicsScene(false);
		IVS.CreateNavigation(false);
		IVS.CreateAISystem(false);
		IVS.ShouldSimulatePhysics(false);
		IVS.EnableTraceCollision(true);

		UWorld* NewWorld = UWorld::CreateWorld(
			EWorldType::Game,
			false,
			WorldName,
			InWorldPackage ? InWorldPackage : GetTransientPackage(),
			false,
			ERHIFeatureLevel::Num,
			&IVS);
		if (!NewWorld)
		{
			return nullptr;
		}
		if (bCreatePhysics)
		{
			NewWorld->CreatePhysicsScene(NewWorld->GetWorldSettings());
			NewWorld->bShouldSimulatePhysics = true;
		}
		static_cast<FHeadlessGameInstanceAccessor*>(Instance)->BindWorldContextAndInit(NewWorld, WorldContext);
		return NewWorld;
	}

	inline UWorld* InitializeHeadlessStandalone(
		const TStrongObjectPtr<UGameInstance>& Instance,
		FName WorldName = NAME_None,
		UPackage* InWorldPackage = nullptr,
		bool bCreatePhysics = true)
	{
		return InitializeHeadlessStandalone(Instance.Get(), WorldName, InWorldPackage, bCreatePhysics);
	}

	inline void ShutdownHeadlessGameInstance(UGameInstance* Instance)
	{
		if (Instance)
		{
			TGuardValue<bool> CommandletGuard(PRIVATE_GIsRunningCommandlet, true);
			Instance->Shutdown();
		}
	}

	inline void ShutdownHeadlessGameInstance(const TStrongObjectPtr<UGameInstance>& Instance)
	{
		ShutdownHeadlessGameInstance(Instance.Get());
	}

	struct FHeadlessGameWorld
	{
		TStrongObjectPtr<UGameInstance> GameInstance;
		UWorld* World = nullptr;
		FString LastError;

		bool Create(const TCHAR* NamePrefix = TEXT("ASGameWorld"), bool bCreatePhysics = true)
		{
			if (World)
			{
				return true;
			}
			UEngine* Engine = EnsureHeadlessGameEngine();
			if (!Engine)
			{
				LastError = TEXT("Failed to create headless UGameEngine");
				return false;
			}
			const FString Suffix = FGuid::NewGuid().ToString(EGuidFormats::Digits);
			const FName WorldName(*FString::Printf(TEXT("%s_%s"), NamePrefix, *Suffix));

			GameInstance.Reset(NewObject<UGameInstance>(Engine));
			if (!GameInstance.IsValid())
			{
				LastError = TEXT("Failed to create UGameInstance");
				return false;
			}

			FWorldContext& WorldContext = Engine->CreateNewWorldContext(EWorldType::Game);
			WorldContext.OwningGameInstance = GameInstance.Get();

			UWorld::InitializationValues IVS;
			IVS.InitializeScenes(false);
			IVS.AllowAudioPlayback(false);
			IVS.RequiresHitProxies(false);
			IVS.CreatePhysicsScene(false);
			IVS.CreateNavigation(false);
			IVS.CreateAISystem(false);
			IVS.ShouldSimulatePhysics(false);
			IVS.EnableTraceCollision(true);

			World = UWorld::CreateWorld(EWorldType::Game, false, WorldName, GetTransientPackage(), /*bAddToRoot=*/true, ERHIFeatureLevel::Num, &IVS);
			if (!World)
			{
				LastError = TEXT("UWorld::CreateWorld returned null");
				return false;
			}
			if (bCreatePhysics)
			{
				World->CreatePhysicsScene(World->GetWorldSettings());
				World->bShouldSimulatePhysics = true;
			}
			static_cast<FHeadlessGameInstanceAccessor*>(GameInstance.Get())->BindWorldContextAndInit(World, WorldContext);

			FURL Url;
			Url.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
			if (!World->SetGameMode(Url))
			{
				LastError = TEXT("UWorld::SetGameMode failed");
				return false;
			}
			World->InitializeActorsForPlay(Url);
			if (!World->AreActorsInitialized())
			{
				LastError = TEXT("UWorld::InitializeActorsForPlay did not initialize actors");
				return false;
			}
			return true;
		}

		void BeginPlay()
		{
			if (World && !World->HasBegunPlay())
			{
				World->BeginPlay();
			}
		}

		void Tick(float DeltaSeconds = 1.0f / 60.0f, int32 Steps = 1)
		{
			if (!World)
			{
				return;
			}
			for (int32 Index = 0; Index < Steps; ++Index)
			{
				++GFrameCounter;
				World->Tick(LEVELTICK_All, DeltaSeconds);
			}
		}

		template <typename TActor = AActor>
		TActor* SpawnActor(UClass* Class, const FTransform& Transform = FTransform::Identity)
		{
			if (!Class || !Create())
			{
				return nullptr;
			}
			return World->SpawnActor<TActor>(Class, Transform);
		}

		UWorld* GetWorld() const { return World; }
		UGameInstance* GetGameInstance() const { return GameInstance.Get(); }

		void Shutdown()
		{
			if (World)
			{
				if (World->HasBegunPlay())
				{
					World->EndPlay(EEndPlayReason::Quit);
				}
				if (!World->bIsTearingDown)
				{
					World->BeginTearingDown();
				}
				if (GameInstance.IsValid())
				{
					TGuardValue<bool> CommandletGuard(PRIVATE_GIsRunningCommandlet, true);
					GameInstance->Shutdown();
				}
				if (GEngine)
				{
					GEngine->ShutdownWorldNetDriver(World);
				}
				World->DestroyWorld(false);
				if (GEngine)
				{
					GEngine->DestroyWorldContext(World);
				}
				World->RemoveFromRoot();
				World = nullptr;
			}
			GameInstance.Reset();
		}

		~FHeadlessGameWorld()
		{
			Shutdown();
		}
	};
}

// Drop-in headless replacement for CQTest's FActorTestSpawner (no Editor/PIE/Renderer required).
struct FActorTestSpawner
{
	AngelscriptBindTests::FHeadlessGameWorld InnerWorld;

	void InitializeGameSubsystems()
	{
		InnerWorld.Create(TEXT("ASActorTestSpawner"));
	}

	UWorld& GetWorld()
	{
		if (!InnerWorld.GetWorld())
		{
			InnerWorld.Create(TEXT("ASActorTestSpawner"));
		}
		return *InnerWorld.GetWorld();
	}

	UGameInstance* GetGameInstance() const
	{
		return InnerWorld.GetGameInstance();
	}

	template <typename TActor = AActor>
	TActor& SpawnActor(const FActorSpawnParameters& SpawnParameters = FActorSpawnParameters())
	{
		UWorld& W = GetWorld();
		TActor* Actor = W.SpawnActor<TActor>(TActor::StaticClass(), FTransform::Identity, SpawnParameters);
		check(Actor != nullptr);
		return *Actor;
	}

	template <typename TActor = AActor>
	TActor& SpawnActorAt(
		const FVector& Location,
		const FRotator& Rotation,
		const FActorSpawnParameters& SpawnParameters = FActorSpawnParameters(),
		UClass* OverrideClass = nullptr)
	{
		UWorld& W = GetWorld();
		UClass* ClassToSpawn = OverrideClass ? OverrideClass : TActor::StaticClass();
		TActor* Actor = W.SpawnActor<TActor>(ClassToSpawn, FTransform(Rotation, Location), SpawnParameters);
		check(Actor != nullptr);
		return *Actor;
	}
};
