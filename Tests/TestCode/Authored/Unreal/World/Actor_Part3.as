/**
 * @version v1
 * @summary Actor fixture suite part 3 split from Actor.as.
 * @topic Unreal
 * @topic World
 */
/**
 * @begin timer-delayed-spawn-use-case-runs-from-world-timer
 * @summary A delayed world timer that spawns an actor when it fires. C++ verifies the timer went active, that nothing had spawned yet immediately after setup, and that the remaining time fell inside the requested delay.
 * @topic Actor
 */
UCLASS()
class ACoverageTimerDelayedSpawnActor : AActor
{
	UPROPERTY()
	AActor SpawnedActor;

	UPROPERTY()
	bool bSpawnTimerActiveAfterSetup = false;

	UPROPERTY()
	bool bSpawnedAfterDelay = false;

	UPROPERTY()
	bool bSpawnedActorValid = false;

	UPROPERTY()
	int SpawnCount = 0;

	UPROPERTY()
	float SpawnRemainingAfterSetup = 0.0f;

	UPROPERTY()
	bool bSpawnRemainingWithinDelay = false;

	FTimerHandle SpawnHandle;

	/**
	 * Spawn an actor, record the attempt, and mark that the delayed callback ran.
	 *
	 * @Kind Action
	 * @Covers Actor.TimerDelayedSpawnUseCase
	 * @Inputs none
	 * @Return SpawnCount incremented, bSpawnedAfterDelay set, bSpawnedActorValid set from the spawn
	 */
	UFUNCTION()
	void SpawnDelayedActor()
	{
		SpawnedActor = SpawnActor(AActor::StaticClass());
		SpawnCount++;
		bSpawnedAfterDelay = true;
		bSpawnedActorValid = (SpawnedActor != nullptr);
	}

	/**
	 * WorldStory: BeginPlay arms the delayed spawn timer, then records that it went
	 * active and how much time was left on it.
	 *
	 * @Kind WorldStory
	 * @Covers Actor.TimerDelayedSpawnUseCase
	 * @Inputs none
	 * @Return bSpawnTimerActiveAfterSetup true, bSpawnedAfterDelay false, bSpawnRemainingWithinDelay true
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		SpawnHandle = UKismetSystemLibrary::SetTimer(this, FName("SpawnDelayedActor"), 0.2f, false);
		bSpawnTimerActiveAfterSetup = UKismetSystemLibrary::IsTimerActiveHandle(SpawnHandle);
		SpawnRemainingAfterSetup = UKismetSystemLibrary::GetTimerRemainingTimeHandle(SpawnHandle);
		bSpawnRemainingWithinDelay = SpawnRemainingAfterSetup > 0.0f && SpawnRemainingAfterSetup <= 0.25f;
	}

	/**
	 * Observe that a locally constructed actor has spawned nothing and armed no timer.
	 *
	 * @Kind Observe
	 * @Covers Actor.TimerDelayedSpawnUseCase
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when all flags are clear, the count is 0, the remaining time is 0 and
	 * the spawned handle is null
	 * @Boundary local construct
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (SpawnedActor != nullptr)
		{
			return false;
		}
		if (bSpawnTimerActiveAfterSetup)
		{
			return false;
		}
		if (bSpawnedAfterDelay)
		{
			return false;
		}
		if (bSpawnedActorValid)
		{
			return false;
		}
		if (SpawnCount != 0)
		{
			return false;
		}
		if (SpawnRemainingAfterSetup != 0.0f)
		{
			return false;
		}
		return !bSpawnRemainingWithinDelay;
	}
}
/** @end */
/**
 * @begin set-actor-scale-3-d
 * @summary Observe Actor set actor scale 3 d behavior.
 * @topic Unreal
 */
/**
 * @function ObserveSetActorScale3DNominal
 * @summary Observe Actor set actor scale 3 d behavior.
 * @covers AActor.set-actor-scale-3-d
 * @inputs AActor values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected observations:
// Scale becomes (2,3,4). Tick interval becomes 0.25
// then 0. EnableInput creates an input component; DisableInput is issued
// after. SetReplicates(true) then false is visible on GetIsReplicated. Spawn
// helpers return a live actor; null Class is the diagnostic path.
// Boundary/ownership: SetupOwner=Runner for mutations. Spawn cleanup is
// Source via DestroyActor. FixtureIsolated. Null Class is DiagnosticOnly.
bool ObserveSetActorScale3DNominal(AActor Actor)
{
	if (Actor == nullptr)
	{
		throw("TS_AActor_MutationAndLifecycle_01 setup: required Actor is null");
	}
	FVector Before = Actor.GetActorScale3D();
	Actor.SetActorScale3D(FVector(2.0, 3.0, 4.0));
	FVector After = Actor.GetActorScale3D();
	Actor.SetActorScale3D(Before);
	return After.Equals(FVector(2.0, 3.0, 4.0));
}
/** @end */
/**
 * @begin set-actor-tick-interval
 * @summary Source via DestroyActor.
 * @topic Unreal
 */
/**
 * @function ObserveSetActorTickIntervalNominal
 * @summary Source via DestroyActor.
 * @covers AActor.set-actor-tick-interval
 * @inputs AActor values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected observations:

bool ObserveSetActorTickIntervalNominal(AActor Actor)
{
	if (Actor == nullptr)
	{
		throw("TS_AActor_MutationAndLifecycle_01 setup: required Actor is null");
	}
	float32 Before = Actor.GetActorTickInterval();
	Actor.SetActorTickInterval(0.25);
	float32 After = Actor.GetActorTickInterval();
	Actor.SetActorTickInterval(0.0);
	float32 Restored = Actor.GetActorTickInterval();
	Actor.SetActorTickInterval(Before);
	return After == 0.25 && Restored == 0.0;
}
/** @end */
/**
 * @begin enable-input
 * @summary Source via DestroyActor.
 * @topic Unreal
 */
/**
 * @function ObserveEnableInputNominal
 * @summary Source via DestroyActor.
 * @covers AActor.enable-input
 * @inputs AActor values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected observations:

bool ObserveEnableInputNominal(AActor Actor, APlayerController Controller)
{
	if (Actor == nullptr)
	{
		throw("TS_AActor_MutationAndLifecycle_01 setup: required Actor is null");
	}
	if (Controller == nullptr)
	{
		throw("TS_AActor_MutationAndLifecycle_01 setup: required Controller is null");
	}
	Actor.EnableInput(Controller);
	UInputComponent After = Actor.GetInputComponent();
	Actor.DisableInput(Controller);
	return After != nullptr;
}
/** @end */
/**
 * @begin disable-input
 * @summary Source via DestroyActor.
 * @topic Unreal
 */
/**
 * @function ObserveDisableInputNominal
 * @summary Source via DestroyActor.
 * @covers AActor.disable-input
 * @inputs AActor values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected observations:

bool ObserveDisableInputNominal(AActor Actor, APlayerController Controller)
{
	if (Actor == nullptr)
	{
		throw("TS_AActor_MutationAndLifecycle_01 setup: required Actor is null");
	}
	if (Controller == nullptr)
	{
		throw("TS_AActor_MutationAndLifecycle_01 setup: required Controller is null");
	}
	Actor.EnableInput(Controller);
	UInputComponent Before = Actor.GetInputComponent();
	Actor.DisableInput(Controller);
	UInputComponent After = Actor.GetInputComponent();
	return Before != nullptr && After == Before;
}
/** @end */
/**
 * @begin set-replicates
 * @summary Source via DestroyActor.
 * @topic Unreal
 */
/**
 * @function ObserveSetReplicatesNominal
 * @summary Source via DestroyActor.
 * @covers AActor.set-replicates
 * @inputs AActor values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected observations:

bool ObserveSetReplicatesNominal(AActor Actor)
{
	if (Actor == nullptr)
	{
		throw("TS_AActor_MutationAndLifecycle_01 setup: required Actor is null");
	}
	Actor.SetReplicates(true);
	bool bEnabled = Actor.GetIsReplicated();
	Actor.SetReplicates(false);
	bool bDisabled = Actor.GetIsReplicated();
	return bEnabled && !bDisabled;
}
/** @end */
/**
 * @begin spawn-actor
 * @summary Source via DestroyActor.
 * @topic Unreal
 */
/**
 * @function ObserveSpawnActorNominal
 * @summary Source via DestroyActor.
 * @covers AActor.spawn-actor
 * @inputs AActor values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected observations:

bool ObserveSpawnActorNominal()
{
	TSubclassOf<AActor> ActorClass = AActor::StaticClass();
	FTransform SpawnTransform(FRotator::ZeroRotator, FVector(100.0, 0.0, 0.0), FVector::OneVector);
	FActorSpawnParameters Params;
	Params.Name = FName("TS_AActor_SpawnWithParams");
	Params.NameMode = ESpawnActorNameMode::Requested;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AActor FromParams = AActor::SpawnActor(ActorClass, SpawnTransform, Params);
	if (FromParams == nullptr)
	{
		throw("TS_AActor_MutationAndLifecycle_01 setup: spawn with params returned null");
	}
	bool bParamsLocation = FromParams.GetActorLocation().Equals(FVector(100.0, 0.0, 0.0));
	FromParams.DestroyActor();

	AActor FromLocation = AActor::SpawnActor(ActorClass, FVector(200.0, 0.0, 0.0), FRotator::ZeroRotator, FName("TS_AActor_SpawnLocation"));
	if (FromLocation == nullptr)
	{
		throw("TS_AActor_MutationAndLifecycle_01 setup: spawn at location returned null");
	}
	bool bLocation = FromLocation.GetActorLocation().Equals(FVector(200.0, 0.0, 0.0));
	UWorld World = FromLocation.GetWorld();
	FromLocation.DestroyActor();

	AActor FromDefaults = AActor::SpawnActor(ActorClass);
	if (FromDefaults == nullptr)
	{
		throw("TS_AActor_MutationAndLifecycle_01 setup: default spawn returned null");
	}
	FromDefaults.DestroyActor();

	ULevel Level;
	AActor FromLevel = AActor::SpawnActor(ActorClass, FVector::ZeroVector, FRotator::ZeroRotator, NAME_None, false, Level);
	if (FromLevel == nullptr)
	{
		throw("TS_AActor_MutationAndLifecycle_01 setup: spawn with level returned null");
	}
	FromLevel.DestroyActor();

	AActor Deferred = AActor::SpawnActor(ActorClass, FVector(300.0, 0.0, 0.0), FRotator::ZeroRotator, FName("TS_AActor_SpawnDeferred"), true);
	if (Deferred == nullptr)
	{
		throw("TS_AActor_MutationAndLifecycle_01 setup: deferred spawn returned null");
	}
	AActor::FinishSpawningActor(Deferred);
	bool bDeferredLocation = Deferred.GetActorLocation().Equals(FVector(300.0, 0.0, 0.0));
	Deferred.DestroyActor();

	if (World == nullptr)
	{
		throw("TS_AActor_MutationAndLifecycle_01 setup: required World is null");
	}
	FActorSpawnParameters WorldParams;
	WorldParams.Name = FName("TS_AActor_WorldSpawn");
	WorldParams.NameMode = ESpawnActorNameMode::Requested;
	WorldParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AActor FromWorld = World.SpawnActor(ActorClass, SpawnTransform, WorldParams);
	if (FromWorld == nullptr)
	{
		throw("TS_AActor_MutationAndLifecycle_01 setup: world spawn returned null");
	}
	FromWorld.DestroyActor();
	return bParamsLocation && bLocation && bDeferredLocation;
}
/** @end */
/**
 * @begin spawn-persistent-actor
 * @summary Source via DestroyActor.
 * @topic Unreal
 */
/**
 * @function ObserveSpawnPersistentActorNominal
 * @summary Source via DestroyActor.
 * @covers AActor.spawn-persistent-actor
 * @inputs AActor values exercised by this observe
 * @return true when the observe comparison holds
 */
// Expected observations:

bool ObserveSpawnPersistentActorNominal()
{
	TSubclassOf<AActor> ActorClass = AActor::StaticClass();
	FTransform SpawnTransform(FRotator::ZeroRotator, FVector(400.0, 0.0, 0.0), FVector::OneVector);
	FActorSpawnParameters Params;
	Params.Name = FName("TS_AActor_PersistentParams");
	Params.NameMode = ESpawnActorNameMode::Requested;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AActor FromParams = AActor::SpawnPersistentActor(ActorClass, SpawnTransform, Params);
	if (FromParams == nullptr)
	{
		throw("TS_AActor_MutationAndLifecycle_01 setup: persistent spawn with params returned null");
	}
	bool bParamsLocation = FromParams.GetActorLocation().Equals(FVector(400.0, 0.0, 0.0));
	FromParams.DestroyActor();

	AActor FromLocation = AActor::SpawnPersistentActor(ActorClass, FVector(450.0, 0.0, 0.0), FRotator::ZeroRotator, FName("TS_AActor_PersistentLocation"));
	if (FromLocation == nullptr)
	{
		throw("TS_AActor_MutationAndLifecycle_01 setup: persistent spawn at location returned null");
	}
	bool bLocation = FromLocation.GetActorLocation().Equals(FVector(450.0, 0.0, 0.0));
	FromLocation.DestroyActor();

	AActor FromDefaults = AActor::SpawnPersistentActor(ActorClass);
	if (FromDefaults == nullptr)
	{
		throw("TS_AActor_MutationAndLifecycle_01 setup: default persistent spawn returned null");
	}
	FromDefaults.DestroyActor();

	AActor Deferred = AActor::SpawnPersistentActor(ActorClass, FVector::ZeroVector, FRotator::ZeroRotator, NAME_None, true);
	if (Deferred == nullptr)
	{
		throw("TS_AActor_MutationAndLifecycle_01 setup: deferred persistent spawn returned null");
	}
	AActor::FinishSpawningActor(Deferred);
	Deferred.DestroyActor();
	return bParamsLocation && bLocation;
}
/** @end */
/**
 * @begin spawn
 * @summary Observe Actor spawn behavior.
 * @topic Unreal
 */
/**
 * @function ObserveSpawnNominal
 * @summary Observe Actor spawn behavior.
 * @covers AActor.spawn
 * @inputs AActor values exercised by this observe
 * @return true when the observe comparison holds
 */
// Inputs:
// Default Spawn(), location (100,0,0), NAME_None, explicit name
// n"TS_AActor_TypedSpawn", null ULevel, Identity transform, and
// FActorSpawnParameters with NameMode Requested then Required_ErrorAndReturnNull.
// Expected observations: Each Spawn returns a live actor of the requested type
// at the requested location. Duplicate Required_ErrorAndReturnNull is the
// diagnostic companion.
// Boundary/ownership: Source owns spawn cleanup via DestroyActor.
// FixtureIsolated. Duplicate-name path is DiagnosticOnly.
bool ObserveSpawnNominal()
{
	AActor DefaultSpawned = AActor::Spawn();
	if (DefaultSpawned == nullptr)
	{
		throw("TS_AActor_MutationAndLifecycle_02 setup: AActor::Spawn() returned null");
	}
	DefaultSpawned.DestroyActor();

	AActor LocationSpawned = AActor::Spawn(FVector(100.0, 0.0, 0.0), FRotator::ZeroRotator, FName("TS_AActor_TypedSpawn"));
	if (LocationSpawned == nullptr)
	{
		throw("TS_AActor_MutationAndLifecycle_02 setup: AActor::Spawn(location) returned null");
	}
	bool bLocation = LocationSpawned.GetActorLocation().Equals(FVector(100.0, 0.0, 0.0));
	LocationSpawned.DestroyActor();

	ULevel Level;
	AActor LevelSpawned = AActor::Spawn(FVector::ZeroVector, FRotator::ZeroRotator, NAME_None, Level);
	if (LevelSpawned == nullptr)
	{
		throw("TS_AActor_MutationAndLifecycle_02 setup: AActor::Spawn(level) returned null");
	}
	LevelSpawned.DestroyActor();

	FTransform SpawnTransform(FRotator::ZeroRotator, FVector(125.0, 250.0, 375.0), FVector::OneVector);
	FActorSpawnParameters Params;
	Params.Name = FName("TS_AActor_TypedParams");
	Params.NameMode = ESpawnActorNameMode::Requested;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AActor ParamSpawned = AActor::Spawn(SpawnTransform, Params);
	if (ParamSpawned == nullptr)
	{
		throw("TS_AActor_MutationAndLifecycle_02 setup: AActor::Spawn(params) returned null");
	}
	bool bParamsLocation = ParamSpawned.GetActorLocation().Equals(FVector(125.0, 250.0, 375.0));
	ParamSpawned.DestroyActor();

	APlayerController Controller = APlayerController::Spawn();
	if (Controller == nullptr)
	{
		throw("TS_AActor_MutationAndLifecycle_02 setup: APlayerController::Spawn() returned null");
	}
	Controller.DestroyActor();

	APawn Pawn = APawn::Spawn(FVector(0.0, 100.0, 0.0));
	if (Pawn == nullptr)
	{
		throw("TS_AActor_MutationAndLifecycle_02 setup: APawn::Spawn() returned null");
	}
	bool bPawnLocation = Pawn.GetActorLocation().Equals(FVector(0.0, 100.0, 0.0));
	Pawn.DestroyActor();
	return bLocation && bParamsLocation && bPawnLocation;
}
/** @end */
/**
 * @begin finish-spawning-actor
 * @summary Observe Actor finish spawning actor behavior.
 * @topic Unreal
 */
/**
 * @function ObserveFinishSpawningActorNominal
 * @summary Observe Actor finish spawning actor behavior.
 * @covers AActor.finish-spawning-actor
 * @inputs AActor values exercised by this observe
 * @return true when the observe comparison holds
 */
// handle, current actor transform, and
// FTransform at (350,0,0).
// Expected observations: nullptr is ignored. A deferred actor becomes
// finishable and reports the requested location after the transform overload.
// Boundary/ownership: nullptr is ignored (API contract, not setup failure).
// An actor that has begun play raises a script exception. Source destroys
// finished actors. FixtureIsolated.
bool ObserveFinishSpawningActorNominal()
{
	AActor NullActor;
	AActor::FinishSpawningActor(NullActor);
	AActor::FinishSpawningActor(NullActor, FTransform());
	bool bNullIgnored = NullActor == nullptr;

	TSubclassOf<AActor> ActorClass = AActor::StaticClass();
	AActor Deferred = AActor::SpawnActor(ActorClass, FVector(300.0, 0.0, 0.0), FRotator::ZeroRotator, FName("TS_AActor_FinishDeferred"), true);
	if (Deferred == nullptr)
	{
		throw("TS_AActor_NamespaceAndGlobalFunctions_01 setup: deferred SpawnActor returned null");
	}
	AActor::FinishSpawningActor(Deferred);
	FVector AfterCurrent = Deferred.GetActorLocation();
	bool bCurrentTransformUsed = AfterCurrent.Equals(FVector(300.0, 0.0, 0.0));
	Deferred.DestroyActor();

	AActor DeferredTransform = AActor::SpawnActor(ActorClass, FVector::ZeroVector, FRotator::ZeroRotator, FName("TS_AActor_FinishTransform"), true);
	if (DeferredTransform == nullptr)
	{
		throw("TS_AActor_NamespaceAndGlobalFunctions_01 setup: deferred transform SpawnActor returned null");
	}
	FTransform SpawnTransform(FRotator::ZeroRotator, FVector(350.0, 0.0, 0.0), FVector::OneVector);
	AActor::FinishSpawningActor(DeferredTransform, SpawnTransform);
	FVector AfterExplicit = DeferredTransform.GetActorLocation();
	bool bExplicitTransformUsed = AfterExplicit.Equals(FVector(350.0, 0.0, 0.0));
	DeferredTransform.DestroyActor();

	AActor PersistentDeferred = AActor::SpawnPersistentActor(ActorClass, FVector(450.0, 0.0, 0.0), FRotator::ZeroRotator, FName("TS_AActor_FinishPersistent"), true);
	if (PersistentDeferred == nullptr)
	{
		throw("TS_AActor_NamespaceAndGlobalFunctions_01 setup: deferred SpawnPersistentActor returned null");
	}
	AActor::FinishSpawningActor(PersistentDeferred);
	FVector AfterPersistent = PersistentDeferred.GetActorLocation();
	bool bPersistentFinished = AfterPersistent.Equals(FVector(450.0, 0.0, 0.0));
	PersistentDeferred.DestroyActor();
	return bNullIgnored && bCurrentTransformUsed && bExplicitTransformUsed && bPersistentFinished;
}
/** @end */
/**
 * @begin is-actor-initialized
 * @summary Observe Actor is actor initialized behavior.
 * @topic Unreal
 */
/**
 * @function ObserveIsActorInitializedNominal
 * @summary Observe Actor is actor initialized behavior.
 * @covers AActor.is-actor-initialized
 * @inputs AActor values exercised by this observe
 * @return true when the observe comparison holds
 */
// keeps a sentinel at
// index 0 (append-without-clear).
// Boundary/ownership: SetupOwner=Runner. CleanupOwner=Runner. FixtureIsolated.
bool ObserveIsActorInitializedNominal(AActor Actor, bool bExpectInitialized)
{
	if (Actor == nullptr)
	{
		throw("TS_AActor_Queries_01 setup: required Actor is null");
	}
	return Actor.IsActorInitialized() == bExpectInitialized;
}
/** @end */
/**
 * @begin has-actor-begun-play
 * @summary Boundary/ownership: SetupOwner=Runner.
 * @topic Unreal
 */
/**
 * @function ObserveHasActorBegunPlayNominal
 * @summary Boundary/ownership: SetupOwner=Runner.
 * @covers AActor.has-actor-begun-play
 * @inputs AActor values exercised by this observe
 * @return true when the observe comparison holds
 */
// keeps a sentinel at

bool ObserveHasActorBegunPlayNominal(AActor Actor, bool bExpectBegunPlay)
{
	if (Actor == nullptr)
	{
		throw("TS_AActor_Queries_01 setup: required Actor is null");
	}
	return Actor.HasActorBegunPlay() == bExpectBegunPlay;
}
/** @end */
/**
 * @begin is-hidden
 * @summary Boundary/ownership: SetupOwner=Runner.
 * @topic Unreal
 */
/**
 * @function ObserveIsHiddenNominal
 * @summary Boundary/ownership: SetupOwner=Runner.
 * @covers AActor.is-hidden
 * @inputs AActor values exercised by this observe
 * @return true when the observe comparison holds
 */
// keeps a sentinel at

bool ObserveIsHiddenNominal(AActor Actor, bool bExpectHidden)
{
	if (Actor == nullptr)
	{
		throw("TS_AActor_Queries_01 setup: required Actor is null");
	}
	return Actor.IsHidden() == bExpectHidden;
}
/** @end */
/**
 * @begin get-actor-location
 * @summary Boundary/ownership: SetupOwner=Runner.
 * @topic Unreal
 */
/**
 * @function ObserveGetActorLocationNominal
 * @summary Boundary/ownership: SetupOwner=Runner.
 * @covers AActor.get-actor-location
 * @inputs AActor values exercised by this observe
 * @return true when the observe comparison holds
 */
// keeps a sentinel at

bool ObserveGetActorLocationNominal(AActor Actor, const FVector& Expected)
{
	if (Actor == nullptr)
	{
		throw("TS_AActor_Queries_01 setup: required Actor is null");
	}
	return Actor.GetActorLocation().Equals(Expected);
}
/** @end */
/**
 * @begin get-actor-rotation
 * @summary Boundary/ownership: SetupOwner=Runner.
 * @topic Unreal
 */
/**
 * @function ObserveGetActorRotationNominal
 * @summary Boundary/ownership: SetupOwner=Runner.
 * @covers AActor.get-actor-rotation
 * @inputs AActor values exercised by this observe
 * @return true when the observe comparison holds
 */
// keeps a sentinel at

bool ObserveGetActorRotationNominal(AActor Actor, const FRotator& Expected)
{
	if (Actor == nullptr)
	{
		throw("TS_AActor_Queries_01 setup: required Actor is null");
	}
	return Actor.GetActorRotation().Equals(Expected, 0.01);
}
/** @end */
/**
 * @begin get-actor-name-or-label
 * @summary Boundary/ownership: SetupOwner=Runner.
 * @topic Unreal
 */
/**
 * @function ObserveGetActorNameOrLabelNominal
 * @summary Boundary/ownership: SetupOwner=Runner.
 * @covers AActor.get-actor-name-or-label
 * @inputs AActor values exercised by this observe
 * @return true when the observe comparison holds
 */
// keeps a sentinel at

bool ObserveGetActorNameOrLabelNominal(AActor Actor)
{
	if (Actor == nullptr)
	{
		throw("TS_AActor_Queries_01 setup: required Actor is null");
	}
	return Actor.GetActorNameOrLabel().Len() > 0;
}
/** @end */
/**
 * @begin get-game-instance
 * @summary Boundary/ownership: SetupOwner=Runner.
 * @topic Unreal
 */
/**
 * @function ObserveGetGameInstanceNominal
 * @summary Boundary/ownership: SetupOwner=Runner.
 * @covers AActor.get-game-instance
 * @inputs AActor values exercised by this observe
 * @return true when the observe comparison holds
 */
// keeps a sentinel at

bool ObserveGetGameInstanceNominal(AActor Actor, bool bExpectInstance)
{
	if (Actor == nullptr)
	{
		throw("TS_AActor_Queries_01 setup: required Actor is null");
	}
	UGameInstance Instance = Actor.GetGameInstance();
	if (bExpectInstance)
	{
		return Instance != nullptr;
	}
	return Instance == nullptr;
}
/** @end */
/**
 * @begin get-components-by-class
 * @summary Boundary/ownership: SetupOwner=Runner.
 * @topic Unreal
 */
/**
 * @function ObserveGetComponentsByClassNominal
 * @summary Boundary/ownership: SetupOwner=Runner.
 * @covers AActor.get-components-by-class
 * @inputs AActor values exercised by this observe
 * @return true when the observe comparison holds
 */
// keeps a sentinel at

bool ObserveGetComponentsByClassNominal(AActor Actor, UActorComponent Sentinel)
{
	if (Actor == nullptr)
	{
		throw("TS_AActor_Queries_01 setup: required Actor is null");
	}
	TArray<UActorComponent> Inferred;
	Inferred.Add(Sentinel);
	int32 InferredBefore = Inferred.Num();
	Actor.GetComponentsByClass(Inferred);
	TArray<UActorComponent> Explicit;
	Explicit.Add(Sentinel);
	int32 ExplicitBefore = Explicit.Num();
	Actor.GetComponentsByClass(UActorComponent::StaticClass(), Explicit);
	return Inferred.Num() >= InferredBefore && Inferred[0] == Sentinel && Explicit.Num() >= ExplicitBefore && Explicit[0] == Sentinel;
}
/** @end */
/**
 * @begin get-instigator
 * @summary Boundary/ownership: SetupOwner=Runner.
 * @topic Unreal
 */
/**
 * @function ObserveGetInstigatorNominal
 * @summary Boundary/ownership: SetupOwner=Runner.
 * @covers AActor.get-instigator
 * @inputs AActor values exercised by this observe
 * @return true when the observe comparison holds
 */
// keeps a sentinel at

bool ObserveGetInstigatorNominal(AActor Actor, APawn Expected)
{
	if (Actor == nullptr)
	{
		throw("TS_AActor_Queries_01 setup: required Actor is null");
	}
	return Actor.GetInstigator() == Expected;
}
/** @end */
/**
 * @begin get-instigator-controller
 * @summary Null required fixtures throw.
 * @topic Unreal
 */
/**
 * @function ObserveGetInstigatorControllerNominal
 * @summary Null required fixtures throw.
 * @covers AActor.get-instigator-controller
 * @inputs AActor values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetInstigatorControllerNominal(AActor Actor, AController Expected)
{
	if (Actor == nullptr)
	{
		throw("TS_AActor_Queries_02 setup: required Actor is null");
	}
	TSubclassOf<AActor> ActorClass = AActor::StaticClass();
	AActor Cdo = ActorClass.GetDefaultObject();
	AController CdoController = Cdo.GetInstigatorController();
	return CdoController == nullptr && Actor.GetInstigatorController() == Expected;
}
/** @end */
/**
 * @begin get-input-component
 * @summary Null required fixtures throw.
 * @topic Unreal
 */
/**
 * @function ObserveGetInputComponentNominal
 * @summary Null required fixtures throw.
 * @covers AActor.get-input-component
 * @inputs AActor values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetInputComponentNominal(AActor Actor, APlayerController Controller)
{
	if (Actor == nullptr)
	{
		throw("TS_AActor_Queries_02 setup: required Actor is null");
	}
	if (Controller == nullptr)
	{
		throw("TS_AActor_Queries_02 setup: required Controller is null");
	}
	TSubclassOf<AActor> ActorClass = AActor::StaticClass();
	AActor Cdo = ActorClass.GetDefaultObject();
	UInputComponent CdoInput = Cdo.GetInputComponent();
	UInputComponent Before = Actor.GetInputComponent();
	Actor.EnableInput(Controller);
	UInputComponent After = Actor.GetInputComponent();
	Actor.DisableInput(Controller);
	return CdoInput == nullptr && Before == nullptr && After != nullptr;
}
/** @end */
/**
 * @begin get-all-actors-of-class
 * @summary Null required fixtures throw.
 * @topic Unreal
 */
/**
 * @function ObserveGetAllActorsOfClassNominal
 * @summary Null required fixtures throw.
 * @covers AActor.get-all-actors-of-class
 * @inputs AActor values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetAllActorsOfClassNominal(AActor Actor)
{
	if (Actor == nullptr)
	{
		throw("TS_AActor_Queries_02 setup: required Actor is null");
	}
	TArray<AActor> Inferred;
	AActor InferredSentinel;
	Inferred.Add(InferredSentinel);
	int32 InferredBefore = Inferred.Num();
	AActor::GetAllActorsOfClass(Inferred);

	TArray<AActor> Explicit;
	AActor ExplicitSentinel;
	Explicit.Add(ExplicitSentinel);
	int32 ExplicitBefore = Explicit.Num();
	AActor::GetAllActorsOfClass(AActor::StaticClass(), Explicit);

	TArray<AActor> AfterPawnFilter;
	AActor PawnSentinel;
	AfterPawnFilter.Add(PawnSentinel);
	AActor::GetAllActorsOfClass(APawn::StaticClass(), AfterPawnFilter);

	bool bInferred = Inferred.Num() >= InferredBefore && Inferred[0] == InferredSentinel;
	bool bExplicit = Explicit.Num() >= ExplicitBefore && Explicit[0] == ExplicitSentinel;
	bool bPawnSentinel = AfterPawnFilter.Num() >= 1 && AfterPawnFilter[0] == PawnSentinel;
	bool bFoundActor = false;
	for (int32 Index = 1; Index < Explicit.Num(); ++Index)
	{
		if (Explicit[Index] == Actor)
		{
			bFoundActor = true;
		}
	}
	return bInferred && bExplicit && bPawnSentinel && bFoundActor;
}
/** @end */
/**
 * @begin get-all-actors-of-class-with-tag
 * @summary Null required fixtures throw.
 * @topic Unreal
 */
/**
 * @function ObserveGetAllActorsOfClassWithTagNominal
 * @summary Null required fixtures throw.
 * @covers AActor.get-all-actors-of-class-with-tag
 * @inputs AActor values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetAllActorsOfClassWithTagNominal(AActor Actor)
{
	if (Actor == nullptr)
	{
		throw("TS_AActor_Queries_02 setup: required Actor is null");
	}
	Actor.Tags.Add(FName("TestTag"));

	TArray<AActor> Tagged;
	AActor Sentinel;
	Tagged.Add(Sentinel);
	int32 Before = Tagged.Num();
	AActor::GetAllActorsOfClassWithTag(FName("TestTag"), Tagged);

	TArray<AActor> Missing;
	AActor MissingSentinel;
	Missing.Add(MissingSentinel);
	AActor::GetAllActorsOfClassWithTag(FName("MissingTestTag"), Missing);

	bool bPreserved = Tagged.Num() >= Before && Tagged[0] == Sentinel;
	bool bFound = false;
	for (int32 Index = 1; Index < Tagged.Num(); ++Index)
	{
		if (Tagged[Index] == Actor)
		{
			bFound = true;
		}
	}
	bool bMissingKeepsSentinel = Missing.Num() >= 1 && Missing[0] == MissingSentinel;
	return bPreserved && bFound && bMissingKeepsSentinel;
}
/** @end */
/**
 * @begin world-context
 * @summary Observe Actor world context behavior.
 * @topic Unreal
 */
/**
 * @function ObserveWorldContextNominal
 * @summary Observe Actor world context behavior.
 * @covers UWorld.world-context
 * @inputs UWorld values exercised by this observe
 * @return true when the observe comparison holds
 */
// Boundary/ownership: ServerTravel can change the
// running map (SubprocessOnly).
// WorldType aliases the world field. GFrameNumber is process global.
// Missing World or allow-flag is setup failure.
// __WorldContext returns the implicit script world object, or null.
bool ObserveWorldContextNominal(bool bExpectContext)
{
	UObject Context = __WorldContext();
	if (bExpectContext)
	{
		return Context != nullptr;
	}
	return Context == nullptr;
}
/** @end */
/**
 * @begin server-travel
 * @summary ServerTravel changes the running map.
 * @topic Unreal
 */
/**
 * @function ObserveServerTravelNominal
 * @summary ServerTravel changes the running map.
 * @covers UWorld.server-travel
 * @inputs UWorld values exercised by this observe
 * @return true when the observe comparison holds
 */
// Boundary/ownership: ServerTravel can change the

bool ObserveServerTravelNominal(UWorld World, bool bAllowTravel, const FString& Url, bool bAbsolute, bool bShouldSkipGameNotify, bool bExpectTravel)
{
	if (World == nullptr)
	{
		throw("TS_UWorld_Behavior_01 setup: required World is null");
	}
	if (!bAllowTravel)
	{
		throw("TS_UWorld_Behavior_01 setup: ServerTravel requires SubprocessOnly host");
	}
	return World.ServerTravel(Url, bAbsolute, bShouldSkipGameNotify) == bExpectTravel;
}
/** @end */
/**
 * @begin world-worldtype-published-eworldtype
 * @summary World.WorldType is the published EWorldType field.
 * @topic Unreal
 */
/**
 * @function ObserveSurface035Nominal
 * @summary World.WorldType is the published EWorldType field.
 * @covers UWorld.world-worldtype-published-eworldtype
 * @inputs UWorld values exercised by this observe
 * @return true when the observe comparison holds
 */
// Boundary/ownership: ServerTravel can change the

bool ObserveSurface035Nominal(UWorld World, EWorldType Expected)
{
	if (World == nullptr)
	{
		throw("TS_UWorld_Behavior_01 setup: required World is null");
	}
	return World.WorldType == Expected;
}
/** @end */
/**
 * @begin gframenumber-process-global-unsigned
 * @summary GFrameNumber is the process-global unsigned frame counter.
 * @topic Unreal
 */
/**
 * @function ObserveSurface036Nominal
 * @summary GFrameNumber is the process-global unsigned frame counter.
 * @covers UWorld.gframenumber-process-global-unsigned
 * @inputs UWorld values exercised by this observe
 * @return true when the observe comparison holds
 */
// Boundary/ownership: ServerTravel can change the

bool ObserveSurface036Nominal(uint ExpectedMinimum)
{
	return GFrameNumber >= ExpectedMinimum;
}
/** @end */
/**
 * @begin eworldtype-copy-equals-source
 * @summary EWorldType copy equals the source.
 * @topic Unreal
 */
/**
 * @function ObserveSurface001Nominal
 * @summary EWorldType copy equals the source.
 * @covers UWorld.eworldtype-copy-equals-source
 * @inputs UWorld values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSurface001Nominal()
{
	EWorldType Game = EWorldType::Game;
	EWorldType Copied = Game;
	Copied = EWorldType::Editor;
	return Copied == EWorldType::Editor && Game == EWorldType::Game && Game != EWorldType::None;
}
/** @end */
/**
 * @begin enetmode-copy-equals-source
 * @summary ENetMode copy equals the source.
 * @topic Unreal
 */
/**
 * @function ObserveSurface010Nominal
 * @summary ENetMode copy equals the source.
 * @covers UWorld.enetmode-copy-equals-source
 * @inputs UWorld values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSurface010Nominal()
{
	ENetMode Standalone = ENetMode::NM_Standalone;
	ENetMode Copied = Standalone;
	Copied = ENetMode::NM_Client;
	return Copied == ENetMode::NM_Client && Standalone == ENetMode::NM_Standalone && Standalone != ENetMode::NM_MAX;
}
/** @end */
/**
 * @begin set-game-instance
 * @summary Missing World or GameInstance is setup failure.
 * @topic Unreal
 */
/**
 * @function ObserveSetGameInstanceNominal
 * @summary Missing World or GameInstance is setup failure.
 * @covers UWorld.set-game-instance
 * @inputs UWorld values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSetGameInstanceNominal(UWorld World, UGameInstance GameInstance)
{
	if (World == nullptr)
	{
		throw("TS_UWorld_MutationAndLifecycle_01 setup: required World is null");
	}
	if (GameInstance == nullptr)
	{
		throw("TS_UWorld_MutationAndLifecycle_01 setup: required GameInstance is null");
	}
	UGameInstance Original = World.GetGameInstance();
	World.SetGameInstance(GameInstance);
	UGameInstance After = World.GetGameInstance();
	World.SetGameInstance(Original);
	UGameInstance Restored = World.GetGameInstance();
	return After == GameInstance && Restored == Original;
}
/** @end */
/**
 * @begin eworldtype-none-copies-equal
 * @summary EWorldType::None copies equal to None and differs from Game.
 * @topic Unreal
 */
/**
 * @function ObserveSurface002Nominal
 * @summary EWorldType::None copies equal to None and differs from Game.
 * @covers UWorld.eworldtype-none-copies-equal
 * @inputs UWorld values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSurface002Nominal()
{
	EWorldType Value = EWorldType::None;
	EWorldType Copied = Value;
	return Copied == EWorldType::None && Value != EWorldType::Game;
}
/** @end */
/**
 * @begin eworldtype-game-equals-game
 * @summary EWorldType::Game equals Game and differs from None.
 * @topic Unreal
 */
/**
 * @function ObserveSurface003Nominal
 * @summary EWorldType::Game equals Game and differs from None.
 * @covers UWorld.eworldtype-game-equals-game
 * @inputs UWorld values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSurface003Nominal()
{
	EWorldType Value = EWorldType::Game;
	return Value == EWorldType::Game && Value != EWorldType::None;
}
/** @end */
/**
 * @begin eworldtype-editor-equals-editor
 * @summary EWorldType::Editor equals Editor and differs from Game.
 * @topic Unreal
 */
/**
 * @function ObserveSurface004Nominal
 * @summary EWorldType::Editor equals Editor and differs from Game.
 * @covers UWorld.eworldtype-editor-equals-editor
 * @inputs UWorld values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSurface004Nominal()
{
	EWorldType Value = EWorldType::Editor;
	return Value == EWorldType::Editor && Value != EWorldType::Game;
}
/** @end */
/**
 * @begin eworldtype-pie-equals-pie
 * @summary EWorldType::PIE equals PIE and differs from Editor.
 * @topic Unreal
 */
/**
 * @function ObserveSurface005Nominal
 * @summary EWorldType::PIE equals PIE and differs from Editor.
 * @covers UWorld.eworldtype-pie-equals-pie
 * @inputs UWorld values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSurface005Nominal()
{
	EWorldType Value = EWorldType::PIE;
	return Value == EWorldType::PIE && Value != EWorldType::Editor;
}
/** @end */
/**
 * @begin eworldtype-editorpreview-equals-editorpreview
 * @summary EWorldType::EditorPreview equals EditorPreview and differs from PIE.
 * @topic Unreal
 */
/**
 * @function ObserveSurface006Nominal
 * @summary EWorldType::EditorPreview equals EditorPreview and differs from PIE.
 * @covers UWorld.eworldtype-editorpreview-equals-editorpreview
 * @inputs UWorld values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSurface006Nominal()
{
	EWorldType Value = EWorldType::EditorPreview;
	return Value == EWorldType::EditorPreview && Value != EWorldType::PIE;
}
/** @end */
/**
 * @begin eworldtype-gamepreview-equals-gamepreview
 * @summary EWorldType::GamePreview equals GamePreview and differs from EditorPreview.
 * @topic Unreal
 */
/**
 * @function ObserveSurface007Nominal
 * @summary EWorldType::GamePreview equals GamePreview and differs from EditorPreview.
 * @covers UWorld.eworldtype-gamepreview-equals-gamepreview
 * @inputs UWorld values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSurface007Nominal()
{
	EWorldType Value = EWorldType::GamePreview;
	return Value == EWorldType::GamePreview && Value != EWorldType::EditorPreview;
}
/** @end */
/**
 * @begin eworldtype-gamerpc-equals-gamerpc
 * @summary EWorldType::GameRPC equals GameRPC and differs from GamePreview.
 * @topic Unreal
 */
/**
 * @function ObserveSurface008Nominal
 * @summary EWorldType::GameRPC equals GameRPC and differs from GamePreview.
 * @covers UWorld.eworldtype-gamerpc-equals-gamerpc
 * @inputs UWorld values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSurface008Nominal()
{
	EWorldType Value = EWorldType::GameRPC;
	return Value == EWorldType::GameRPC && Value != EWorldType::GamePreview;
}
/** @end */
/**
 * @begin eworldtype-inactive-equals-inactive
 * @summary EWorldType::Inactive equals Inactive and differs from GameRPC.
 * @topic Unreal
 */
/**
 * @function ObserveSurface009Nominal
 * @summary EWorldType::Inactive equals Inactive and differs from GameRPC.
 * @covers UWorld.eworldtype-inactive-equals-inactive
 * @inputs UWorld values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSurface009Nominal()
{
	EWorldType Value = EWorldType::Inactive;
	return Value == EWorldType::Inactive && Value != EWorldType::GameRPC;
}
/** @end */
/**
 * @begin enetmode-nm-client-equals
 * @summary ENetMode::NM_Client equals NM_Client and differs from NM_DedicatedServer.
 * @topic Unreal
 */
/**
 * @function ObserveSurface011Nominal
 * @summary ENetMode::NM_Client equals NM_Client and differs from NM_DedicatedServer.
 * @covers UWorld.enetmode-nm-client-equals
 * @inputs UWorld values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSurface011Nominal()
{
	ENetMode Value = ENetMode::NM_Client;
	return Value == ENetMode::NM_Client && Value != ENetMode::NM_DedicatedServer;
}
/** @end */
/**
 * @begin enetmode-nm-dedicatedserver-equals
 * @summary ENetMode::NM_DedicatedServer equals NM_DedicatedServer and differs from NM_Client.
 * @topic Unreal
 */
/**
 * @function ObserveSurface012Nominal
 * @summary ENetMode::NM_DedicatedServer equals NM_DedicatedServer and differs from NM_Client.
 * @covers UWorld.enetmode-nm-dedicatedserver-equals
 * @inputs UWorld values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSurface012Nominal()
{
	ENetMode Value = ENetMode::NM_DedicatedServer;
	return Value == ENetMode::NM_DedicatedServer && Value != ENetMode::NM_Client;
}
/** @end */
/**
 * @begin enetmode-nm-listenserver-equals
 * @summary ENetMode::NM_ListenServer equals NM_ListenServer and differs from NM_Client.
 * @topic Unreal
 */
/**
 * @function ObserveSurface013Nominal
 * @summary ENetMode::NM_ListenServer equals NM_ListenServer and differs from NM_Client.
 * @covers UWorld.enetmode-nm-listenserver-equals
 * @inputs UWorld values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSurface013Nominal()
{
	ENetMode Value = ENetMode::NM_ListenServer;
	return Value == ENetMode::NM_ListenServer && Value != ENetMode::NM_Client;
}
/** @end */
/**
 * @begin enetmode-nm-standalone-equals
 * @summary ENetMode::NM_Standalone equals NM_Standalone and differs from NM_ListenServer.
 * @topic Unreal
 */
/**
 * @function ObserveSurface014Nominal
 * @summary ENetMode::NM_Standalone equals NM_Standalone and differs from NM_ListenServer.
 * @covers UWorld.enetmode-nm-standalone-equals
 * @inputs UWorld values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSurface014Nominal()
{
	ENetMode Value = ENetMode::NM_Standalone;
	return Value == ENetMode::NM_Standalone && Value != ENetMode::NM_ListenServer;
}
/** @end */
/**
 * @begin enetmode-nm-max-equals
 * @summary ENetMode::NM_MAX equals NM_MAX and differs from NM_Standalone.
 * @topic Unreal
 */
/**
 * @function ObserveSurface015Nominal
 * @summary ENetMode::NM_MAX equals NM_MAX and differs from NM_Standalone.
 * @covers UWorld.enetmode-nm-max-equals
 * @inputs UWorld values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSurface015Nominal()
{
	ENetMode Value = ENetMode::NM_MAX;
	return Value == ENetMode::NM_MAX && Value != ENetMode::NM_Standalone;
}
/** @end */
/**
 * @begin get-current-world
 * @summary Observe Actor get current world behavior.
 * @topic Unreal
 */
/**
 * @function ObserveGetCurrentWorldNominal
 * @summary Observe Actor get current world behavior.
 * @covers UWorld.get-current-world
 * @inputs UWorld values exercised by this observe
 * @return true when the observe comparison holds
 */
// AS-facing API:
// UWorld GetCurrentWorld();
// bool UWorld.IsGameWorld() const;
// bool UWorld.IsEditorWorld() const;
// bool UWorld.IsPreviewWorld() const;
// ENetMode UWorld.GetNetMode() const;
// AGameStateBase UWorld.GetGameState() const;
// float64 UWorld.GetTimeSeconds() const;
// float64 UWorld.GetUnpausedTimeSeconds() const;
// float64 UWorld.GetRealTimeSeconds() const;
// float64 UWorld.GetAudioTimeSeconds() const;
// Inputs: Runner-owned UWorld, expected kind flags, expected ENetMode, expected
// game-state presence, and clock lower bounds.
// Expected observations: returned bool is the exact comparison.
// Boundary/ownership: GetCurrentWorld uses the AngelScript world context.
// Clock values are copies. Do not call ServerTravel. SetupOwner=Runner.
bool ObserveGetCurrentWorldNominal(UWorld World)
{
	if (World == nullptr)
	{
		throw("TS_UWorld_Queries_01 setup: required World is null");
	}
	return GetCurrentWorld() == World;
}
/** @end */
/**
 * @begin is-game-world
 * @summary Clock values are copies.
 * @topic Unreal
 */
/**
 * @function ObserveIsGameWorldNominal
 * @summary Clock values are copies.
 * @covers UWorld.is-game-world
 * @inputs UWorld values exercised by this observe
 * @return true when the observe comparison holds
 */
// AS-facing API:

bool ObserveIsGameWorldNominal(UWorld World, bool bExpectGameWorld)
{
	if (World == nullptr)
	{
		throw("TS_UWorld_Queries_01 setup: required World is null");
	}
	return World.IsGameWorld() == bExpectGameWorld;
}
/** @end */
/**
 * @begin is-editor-world
 * @summary Clock values are copies.
 * @topic Unreal
 */
/**
 * @function ObserveIsEditorWorldNominal
 * @summary Clock values are copies.
 * @covers UWorld.is-editor-world
 * @inputs UWorld values exercised by this observe
 * @return true when the observe comparison holds
 */
// AS-facing API:

bool ObserveIsEditorWorldNominal(UWorld World, bool bExpectEditorWorld)
{
	if (World == nullptr)
	{
		throw("TS_UWorld_Queries_01 setup: required World is null");
	}
	return World.IsEditorWorld() == bExpectEditorWorld;
}
/** @end */
/**
 * @begin is-preview-world
 * @summary Clock values are copies.
 * @topic Unreal
 */
/**
 * @function ObserveIsPreviewWorldNominal
 * @summary Clock values are copies.
 * @covers UWorld.is-preview-world
 * @inputs UWorld values exercised by this observe
 * @return true when the observe comparison holds
 */
// AS-facing API:

bool ObserveIsPreviewWorldNominal(UWorld World, bool bExpectPreviewWorld)
{
	if (World == nullptr)
	{
		throw("TS_UWorld_Queries_01 setup: required World is null");
	}
	return World.IsPreviewWorld() == bExpectPreviewWorld;
}
/** @end */
/**
 * @begin get-net-mode
 * @summary Clock values are copies.
 * @topic Unreal
 */
/**
 * @function ObserveGetNetModeNominal
 * @summary Clock values are copies.
 * @covers UWorld.get-net-mode
 * @inputs UWorld values exercised by this observe
 * @return true when the observe comparison holds
 */
// AS-facing API:

bool ObserveGetNetModeNominal(UWorld World, ENetMode Expected)
{
	if (World == nullptr)
	{
		throw("TS_UWorld_Queries_01 setup: required World is null");
	}
	return World.GetNetMode() == Expected;
}
/** @end */
/**
 * @begin get-game-state
 * @summary Clock values are copies.
 * @topic Unreal
 */
/**
 * @function ObserveGetGameStateNominal
 * @summary Clock values are copies.
 * @covers UWorld.get-game-state
 * @inputs UWorld values exercised by this observe
 * @return true when the observe comparison holds
 */
// AS-facing API:

bool ObserveGetGameStateNominal(UWorld World, bool bExpectGameState)
{
	if (World == nullptr)
	{
		throw("TS_UWorld_Queries_01 setup: required World is null");
	}
	AGameStateBase GameState = World.GetGameState();
	if (bExpectGameState)
	{
		return GameState != nullptr;
	}
	return GameState == nullptr;
}
/** @end */
/**
 * @begin get-time-seconds
 * @summary Clock values are copies.
 * @topic Unreal
 */
/**
 * @function ObserveGetTimeSecondsNominal
 * @summary Clock values are copies.
 * @covers UWorld.get-time-seconds
 * @inputs UWorld values exercised by this observe
 * @return true when the observe comparison holds
 */
// AS-facing API:

bool ObserveGetTimeSecondsNominal(UWorld World, float64 ExpectedMinimum)
{
	if (World == nullptr)
	{
		throw("TS_UWorld_Queries_01 setup: required World is null");
	}
	return World.GetTimeSeconds() >= ExpectedMinimum;
}
/** @end */
