/**
 * @version v1
 * @summary Actor fixture suite part 2 split from Actor.as.
 * @topic Unreal
 * @topic World
 */
/**
 * @begin cross-call
 * @summary Two script actors where one calls a UFUNCTION on the other from its Tick. C++ assigns the target and ticks, then verifies the callee's count. Nothing happens until the target has been assigned.
 * @topic Actor
 */
UCLASS()
class ATestActorCrossCallB : AActor
{
	UPROPERTY()
	int EventCallCount = 0;

	/**
	 * Count each call received from the other actor.
	 *
	 * @Kind Action
	 * @Covers Actor.CrossCall
	 * @Inputs none
	 * @Return EventCallCount incremented once per call
	 */
	UFUNCTION()
	void ReceiveCallFromA()
	{
		EventCallCount += 1;
	}

	/**
	 * Observe that a locally constructed callee has received no calls.
	 *
	 * @Kind Observe
	 * @Covers Actor.CrossCall
	 * @Inputs a callee that has not been called
	 * @Return true when EventCallCount is 0
	 * @Boundary local construct
	 */
	UFUNCTION()
	bool DefaultZero()
	{
		return EventCallCount == 0;
	}
}

UCLASS()
class ATestActorCrossCallA : AActor
{
	UPROPERTY()
	ATestActorCrossCallB TargetActor;

	/**
	 * WorldStory: each Tick calls into the target actor.
	 *
	 * @Kind WorldStory
	 * @Covers Actor.CrossCall
	 * @Inputs the frame delta and the assigned target actor
	 * @Return one ReceiveCallFromA call per tick once the target is set
	 * @Param DeltaTime the frame delta
	 */
	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaTime)
	{
		if (TargetActor != null)
		{
			TargetActor.ReceiveCallFromA();
		}
	}

	/**
	 * Observe that a locally constructed caller has no target assigned.
	 *
	 * @Kind Observe
	 * @Covers Actor.CrossCall
	 * @Inputs a caller whose target has not been assigned
	 * @Return true when TargetActor is null
	 * @Boundary null target
	 */
	UFUNCTION()
	bool DefaultNullTarget()
	{
		return TargetActor == nullptr;
	}
}
/** @end */
/**
 * @begin default-values
 * @summary A default tick interval applied at instance construction. C++ spawns the actor and verifies the interval. The sibling keeps the engine default interval, so the two together separate "the default was applied" from "the.
 * @topic Actor
 */
UCLASS()
class ATestActorDefaultValues : AActor
{
	ATestActorDefaultValues()
	{
		PrimaryActorTick.TickInterval = 0.5f;
	}
}

/**
 * The sibling that keeps the engine default interval, which is the boundary C++
 * compares the overridden interval against.
 *
 * @Covers Actor.DefaultValues
 * @Inputs none
 * @Return an actor with no tick interval override
 * @Boundary engine default interval
 */
UCLASS()
class ATestActorDefaultValuesUnreplicated : AActor
{
	ATestActorDefaultValuesUnreplicated()
	{
		PrimaryActorTick.TickInterval = 0.0f;
	}
}
/** @end */
/**
 * @begin destroy-lifecycle-order
 * @summary The EndPlay and Destroyed overrides recording the order in which the engine ran them when the actor was destroyed. C++ verifies both counts and the relative order. Nothing is recorded until the actor is destroyed.
 * @topic Actor
 */
UCLASS()
class ATestActorDestroyLifecycleOrder : AActor
{
	UPROPERTY()
	int EndPlayCallCount = 0;

	UPROPERTY()
	int DestroyedCallCount = 0;

	UPROPERTY()
	int NextOrder = 0;

	UPROPERTY()
	int EndPlayOrder = 0;

	UPROPERTY()
	int DestroyedOrder = 0;

	/**
	 * WorldStory: EndPlay counts the call and claims the next order token.
	 *
	 * @Kind WorldStory
	 * @Covers Actor.DestroyLifecycleOrder
	 * @Inputs the end play reason supplied by the engine
	 * @Return EndPlayCallCount incremented and EndPlayOrder set to the claimed token
	 * @Param Reason why the actor is ending play
	 */
	UFUNCTION(BlueprintOverride)
	void EndPlay(EEndPlayReason Reason)
	{
		EndPlayCallCount += 1;
		NextOrder += 1;
		EndPlayOrder = NextOrder;
	}

	/**
	 * WorldStory: Destroyed counts the call and claims the next order token.
	 *
	 * @Kind WorldStory
	 * @Covers Actor.DestroyLifecycleOrder
	 * @Inputs none
	 * @Return DestroyedCallCount incremented and DestroyedOrder set to the claimed token
	 */
	UFUNCTION(BlueprintOverride)
	void Destroyed()
	{
		DestroyedCallCount += 1;
		NextOrder += 1;
		DestroyedOrder = NextOrder;
	}

	/**
	 * Observe that a locally constructed actor has recorded nothing.
	 *
	 * @Kind Observe
	 * @Covers Actor.DestroyLifecycleOrder
	 * @Inputs an actor that has not been destroyed
	 * @Return true when both counts and all three order fields are 0
	 * @Boundary local construct
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (EndPlayCallCount != 0)
		{
			return false;
		}
		if (DestroyedCallCount != 0)
		{
			return false;
		}
		if (NextOrder != 0)
		{
			return false;
		}
		if (EndPlayOrder != 0)
		{
			return false;
		}
		return DestroyedOrder == 0;
	}
}
/** @end */
/**
 * @begin handle-destroy-actor-invalidates-reference
 * @summary An actor handle invalidated by DestroyActor. C++ verifies DestroyCalled and InvalidAfterDestroy by path. The CSV NegativeDiagnostic label is a heuristic: the method is a lifecycle oracle, not a compile failure. A missing.
 * @topic Actor
 */
UCLASS()
class ACoverageHandleDestroyActor : AActor
{
	UPROPERTY()
	AActor Victim;

	UPROPERTY()
	bool DestroyCalled = false;

	UPROPERTY()
	bool InvalidAfterDestroy = false;

	/**
	 * WorldStory: BeginPlay spawns a victim, destroys it, then records that the handle
	 * went invalid.
	 *
	 * @Kind WorldStory
	 * @Covers Actor.HandleDestroyActorInvalidatesReference
	 * @Inputs none
	 * @Return DestroyCalled true once the victim was destroyed; InvalidAfterDestroy true once
	 * the handle no longer resolves
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Victim = SpawnActor(AActor::StaticClass());
		if (Victim != nullptr)
		{
			Victim.DestroyActor();
			DestroyCalled = true;
		}
		InvalidAfterDestroy = !IsValid(Victim);
	}

	/**
	 * Observe that a locally constructed actor has destroyed nothing.
	 *
	 * @Kind Observe
	 * @Covers Actor.HandleDestroyActorInvalidatesReference
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when the victim is null, DestroyCalled is clear and InvalidAfterDestroy is clear
	 * @Boundary local construct
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (Victim != nullptr)
		{
			return false;
		}
		if (DestroyCalled)
		{
			return false;
		}
		return !InvalidAfterDestroy;
	}
}
/** @end */
/**
 * @begin interface-bound-methods
 * @summary AActor bound methods exercised before and after BeginPlay, plus the instigator pair. C++ runs the three entrypoints on the spawned actor and expects 1 from each. The null instigator pair is the empty vector that still.
 * @topic Actor
 */
UCLASS()
class ATestActorInterfaceBoundMethods : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent RootScene;

	/**
	 * Exercise the bound methods that must already work before BeginPlay has run, then
	 * mutate the scale and tick interval.
	 *
	 * @Kind Observe
	 * @Covers Actor.InterfaceBoundMethods
	 * @Inputs none
	 * @Return 1 on success; 10 through 70 naming the step that failed
	 */
	UFUNCTION()
	int CheckBeforeBeginPlay()
	{
		if (!IsActorInitialized())
		{
			return 10;
		}
		if (HasActorBegunPlay())
		{
			return 20;
		}
		if (!IsHidden())
		{
			return 30;
		}
		if (!GetActorLocation().Equals(FVector(10.0, 20.0, 30.0)))
		{
			return 40;
		}
		if (!GetActorRotation().Equals(FRotator(5.0, 45.0, 15.0), 0.01))
		{
			return 50;
		}

		SetActorScale3D(FVector(2.0, 3.0, 4.0));
		SetActorTickInterval(0.25f);

		if (GetActorNameOrLabel().Len() <= 0)
		{
			return 60;
		}
		if (!IsValid(GetGameInstance()))
		{
			return 70;
		}

		return 1;
	}

	/**
	 * Confirm that the instigator pair matches what the caller supplies.
	 *
	 * @Kind Observe
	 * @Covers Actor.InterfaceBoundMethods
	 * @Inputs the expected instigator pawn and controller
	 * @Return 1 on success; 100 or 110 naming the step that failed
	 * @Param BaselinePawn the pawn the instigator is expected to be, or null for unset
	 * @Param BaselineController the controller expected, or null for unset
	 * @Boundary null instigator pair
	 */
	UFUNCTION()
	int CheckInstigator(APawn BaselinePawn, AController BaselineController)
	{
		if (GetInstigator() != BaselinePawn)
		{
			return 100;
		}
		if (GetInstigatorController() != BaselineController)
		{
			return 110;
		}

		return 1;
	}

	/**
	 * Exercise the bound methods that only hold once BeginPlay has run.
	 *
	 * @Kind Observe
	 * @Covers Actor.InterfaceBoundMethods
	 * @Inputs none
	 * @Return 1 on success; 80 or 90 naming the step that failed
	 */
	UFUNCTION()
	int CheckAfterBeginPlay()
	{
		if (!HasActorBegunPlay())
		{
			return 80;
		}
		if (!GetActorLocation().Equals(FVector(10.0, 20.0, 30.0)))
		{
			return 90;
		}

		return 1;
	}

	/**
	 * Observe that the instigator check passes when both native instigators are unset.
	 *
	 * @Kind Observe
	 * @Covers Actor.InterfaceBoundMethods
	 * @Inputs no instigator pawn and no instigator controller
	 * @Return CheckInstigator(nullptr, nullptr), expected to be 1
	 * @Boundary null instigator pair
	 */
	UFUNCTION()
	int NullInstigatorReturnsOne()
	{
		return CheckInstigator(nullptr, nullptr);
	}
}
/** @end */
/**
 * @begin interface-spawn-and-query
 * @summary Every spawn syntax followed by the three GetAllActorsOfClass query shapes. C++ runs the entrypoint and expects 1. The spawned class carries a tag and a default marker so both the class and tag queries can resolve it.
 * @topic Actor
 */
UCLASS()
class ATestActorInterfaceSpawned : AActor
{
	ATestActorInterfaceSpawned()
	{
		Tags.Add(FName("ActorInterfaceSpawned"));
	}

	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent RootScene;

	UPROPERTY()
	int Marker = 7;
}

UCLASS()
class ATestActorInterfaceSpawnAndQuery : AActor
{
	/**
	 * Spawn through every supported syntax, then query the results by class and by tag.
	 *
	 * @Kind Observe
	 * @Covers Actor.InterfaceSpawnAndQuery
	 * @Inputs none
	 * @Return 1 on success; 10 through 80 naming the step that failed
	 */
	UFUNCTION()
	int RunSpawnAndQuery()
	{
		AActor NativeSpawned = AActor::Spawn(FVector(100.0, 0.0, 0.0), FRotator::ZeroRotator, FName("ActorInterfaceNativeSpawned"));
		if (!IsValid(NativeSpawned))
		{
			return 10;
		}

		AActor GenericSpawned = SpawnActor(ATestActorInterfaceSpawned::StaticClass(), FVector(200.0, 0.0, 0.0), FRotator::ZeroRotator, FName("ActorInterfaceGenericSpawned"));
		if (!IsValid(GenericSpawned))
		{
			return 20;
		}

		AActor DeferredSpawned = SpawnActor(ATestActorInterfaceSpawned::StaticClass(), FVector(300.0, 0.0, 0.0), FRotator::ZeroRotator, FName("ActorInterfaceDeferredSpawned"), true);
		if (!IsValid(DeferredSpawned))
		{
			return 30;
		}
		FinishSpawningActor(DeferredSpawned);
		if (!DeferredSpawned.GetActorLocation().Equals(FVector(300.0, 0.0, 0.0)))
		{
			return 40;
		}

		AActor DeferredTransformSpawned = SpawnActor(ATestActorInterfaceSpawned::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, FName("ActorInterfaceDeferredTransformSpawned"), true);
		if (!IsValid(DeferredTransformSpawned))
		{
			return 45;
		}
		FinishSpawningActor(DeferredTransformSpawned, FTransform(FRotator::ZeroRotator, FVector(350.0, 0.0, 0.0), FVector::OneVector));
		if (!DeferredTransformSpawned.GetActorLocation().Equals(FVector(350.0, 0.0, 0.0)))
		{
			return 46;
		}

		AActor PersistentSpawned = SpawnPersistentActor(ATestActorInterfaceSpawned::StaticClass(), FVector(400.0, 0.0, 0.0), FRotator::ZeroRotator, FName("ActorInterfacePersistentSpawned"));
		if (!IsValid(PersistentSpawned))
		{
			return 50;
		}

		AActor PersistentDeferredSpawned = SpawnPersistentActor(ATestActorInterfaceSpawned::StaticClass(), FVector(450.0, 0.0, 0.0), FRotator::ZeroRotator, FName("ActorInterfacePersistentDeferredSpawned"), true);
		if (!IsValid(PersistentDeferredSpawned))
		{
			return 55;
		}
		FinishSpawningActor(PersistentDeferredSpawned);
		if (!PersistentDeferredSpawned.GetActorLocation().Equals(FVector(450.0, 0.0, 0.0)))
		{
			return 56;
		}

		TArray<ATestActorInterfaceSpawned> TypedActors;
		GetAllActorsOfClass(TypedActors);
		if (TypedActors.Num() < 5)
		{
			return 60;
		}

		TArray<AActor> ExplicitClassActors;
		GetAllActorsOfClass(ATestActorInterfaceSpawned::StaticClass(), ExplicitClassActors);
		if (ExplicitClassActors.Num() < 5)
		{
			return 70;
		}

		TArray<AActor> TaggedActors;
		GetAllActorsOfClassWithTag(FName("ActorInterfaceSpawned"), TaggedActors);
		if (TaggedActors.Num() < 5)
		{
			return 80;
		}

		return 1;
	}
}
/** @end */
/**
 * @begin multiple-spawn-syntaxes-produce-valid-actors
 * @summary Positional, named-argument, deferred and TSubclassOf SpawnActor calls, each counted separately. C++ verifies all four counts by path. The deferred spawn also writes a tag onto the actor before finishing it.
 * @topic Actor
 */
UCLASS()
class AFunctionalSpawnTargetActor : AActor
{
	UPROPERTY()
	int32 TargetTag = 0;
}

UCLASS()
class AFunctionalSpawnSourceActor : AActor
{
	UPROPERTY()
	int32 PositionalSpawnedCount = 0;

	UPROPERTY()
	int32 NamedSpawnedCount = 0;

	UPROPERTY()
	int32 DeferredSpawnedCount = 0;

	UPROPERTY()
	int32 CastSpawnedCount = 0;

	/**
	 * WorldStory: BeginPlay spawns one target through each of the four supported
	 * syntaxes and counts the ones that resolved.
	 *
	 * @Kind WorldStory
	 * @Covers Actor.MultipleSpawnSyntaxesProduceValidActors
	 * @Inputs none
	 * @Return all four counts == 1
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		AFunctionalSpawnTargetActor PositionalSpawn = Cast<AFunctionalSpawnTargetActor>(SpawnActor(
			AFunctionalSpawnTargetActor::StaticClass(),
			FVector(100.0, 0.0, 0.0),
			FRotator::ZeroRotator));
		if (PositionalSpawn != nullptr)
		{
			PositionalSpawnedCount += 1;
		}

		AFunctionalSpawnTargetActor NamedSpawn = Cast<AFunctionalSpawnTargetActor>(SpawnActor(
			AFunctionalSpawnTargetActor::StaticClass(),
			Location = FVector(0.0, 100.0, 0.0),
			Rotation = FRotator::ZeroRotator));
		if (NamedSpawn != nullptr)
		{
			NamedSpawnedCount += 1;
		}

		AActor DeferredSpawn = SpawnActor(
			AFunctionalSpawnTargetActor::StaticClass(),
			Location = FVector(0.0, 0.0, 100.0),
			Rotation = FRotator::ZeroRotator,
			bDeferredSpawn = true);
		if (DeferredSpawn != nullptr)
		{
			AFunctionalSpawnTargetActor TypedDeferred = Cast<AFunctionalSpawnTargetActor>(DeferredSpawn);
			if (TypedDeferred != nullptr)
			{
				TypedDeferred.TargetTag = 99;
			}
			FinishSpawningActor(DeferredSpawn);
			DeferredSpawnedCount += 1;
		}

		TSubclassOf<AFunctionalSpawnTargetActor> TargetSubclass = AFunctionalSpawnTargetActor::StaticClass();
		AFunctionalSpawnTargetActor TypedSpawn = Cast<AFunctionalSpawnTargetActor>(SpawnActor(TargetSubclass));
		if (TypedSpawn != nullptr)
		{
			CastSpawnedCount += 1;
		}
	}

	/**
	 * Observe that a locally constructed source has spawned nothing.
	 *
	 * @Kind Observe
	 * @Covers Actor.MultipleSpawnSyntaxesProduceValidActors
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when all four counts are 0
	 * @Boundary local construct
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (PositionalSpawnedCount != 0)
		{
			return false;
		}
		if (NamedSpawnedCount != 0)
		{
			return false;
		}
		if (DeferredSpawnedCount != 0)
		{
			return false;
		}
		return CastSpawnedCount == 0;
	}
}
/** @end */
/**
 * @begin multi-spawn
 * @summary A BeginPlay override counted on every spawned instance. C++ spawns three instances and verifies each count reaches 1. The spawn is the C++ fixture oracle rather than a script-side SpawnActor.
 * @topic Actor
 */
UCLASS()
class ATestActorMultiSpawn : AActor
{
	UPROPERTY()
	int EventCallCount = 0;

	/**
	 * WorldStory: BeginPlay counts each dispatch on this instance.
	 *
	 * @Kind WorldStory
	 * @Covers Actor.MultiSpawn
	 * @Inputs none
	 * @Return EventCallCount == 1 on every spawned instance
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		EventCallCount += 1;
	}

	/**
	 * Observe that a locally constructed instance has not begun play.
	 *
	 * @Kind Observe
	 * @Covers Actor.MultiSpawn
	 * @Inputs an instance that has not begun play
	 * @Return true when EventCallCount is 0
	 * @Boundary local construct
	 */
	UFUNCTION()
	bool DefaultZero()
	{
		return EventCallCount == 0;
	}
}
/** @end */
/**
 * @begin pause-unpause-and-clear-transitions-are-observable
 * @summary A looping timer walked through set, pause, unpause and clear, with the paused state recorded after each transition. The CSV NegativeDiagnostic label is a heuristic: the method is a timer state-machine oracle, not a.
 * @topic Actor
 */
UCLASS()
class AFunctionalTimerActor : AActor
{
	UPROPERTY()
	FTimerHandle LoopingHandle;

	UPROPERTY()
	bool bAfterSetIsPaused = false;

	UPROPERTY()
	bool bAfterPauseIsPaused = false;

	UPROPERTY()
	bool bAfterUnPauseIsPaused = false;

	UPROPERTY()
	bool bAfterClearIsPaused = false;

	/**
	 * The callback the looping timer fires into.
	 *
	 * @Kind EventHandler
	 * @Covers Actor.PauseUnpauseAndClearTransitionsAreObservable
	 * @Inputs none
	 * @Return nothing; the timer state machine is what the test observes
	 */
	UFUNCTION()
	void NoopTimerCallback()
	{
	}

	/**
	 * WorldStory: BeginPlay starts a looping timer, then records the paused state
	 * after each of the pause, unpause and clear transitions.
	 *
	 * @Kind WorldStory
	 * @Covers Actor.PauseUnpauseAndClearTransitionsAreObservable
	 * @Inputs none
	 * @Return false, true, false, false in that order
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		LoopingHandle = UKismetSystemLibrary::SetTimer(this, FName("NoopTimerCallback"), 0.5f, true);
		bAfterSetIsPaused = UKismetSystemLibrary::IsTimerPausedHandle(LoopingHandle);

		UKismetSystemLibrary::PauseTimerHandle(LoopingHandle);
		bAfterPauseIsPaused = UKismetSystemLibrary::IsTimerPausedHandle(LoopingHandle);

		UKismetSystemLibrary::UnPauseTimerHandle(LoopingHandle);
		bAfterUnPauseIsPaused = UKismetSystemLibrary::IsTimerPausedHandle(LoopingHandle);

		UKismetSystemLibrary::ClearAndInvalidateTimerHandle(LoopingHandle);
		bAfterClearIsPaused = UKismetSystemLibrary::IsTimerPausedHandle(LoopingHandle);
	}

	/**
	 * Observe that a locally constructed actor has recorded no timer state.
	 *
	 * @Kind Observe
	 * @Covers Actor.PauseUnpauseAndClearTransitionsAreObservable
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when all four flags are clear
	 * @Boundary local construct
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (bAfterSetIsPaused)
		{
			return false;
		}
		if (bAfterPauseIsPaused)
		{
			return false;
		}
		if (bAfterUnPauseIsPaused)
		{
			return false;
		}
		return !bAfterClearIsPaused;
	}
}
/** @end */
/**
 * @begin pawn-controller-and-local-control-queries
 * @summary Controller and local-control queries on an unpossessed pawn, collected into one bitmask. C++ spawns the pawn and compares the mask with the native query results. Nothing is recorded until the query runs.
 * @topic Actor
 */
UCLASS()
class ACoverageNetworkingPawnControllerQueries : APawn
{
	UPROPERTY()
	int LastQueriedMask = 0;

	/**
	 * Collect the six controller and local-control states of an unpossessed pawn into
	 * one bitmask.
	 *
	 * @Kind Observe
	 * @Covers Actor.PawnControllerAndLocalControlQueries
	 * @Inputs none
	 * @Return the mask, with a bit per query that reports the unpossessed value
	 */
	UFUNCTION()
	int QueryUnpossessedPawnControllerState()
	{
		int Mask = 0;

		if (GetController() == null)
		{
			Mask |= 1;
		}
		if (GetPlayerController() == null)
		{
			Mask |= 2;
		}
		if (!IsLocallyControlled())
		{
			Mask |= 4;
		}
		if (!IsPlayerControlled())
		{
			Mask |= 8;
		}
		if (!IsBotControlled())
		{
			Mask |= 16;
		}
		if (GetPlayerState() == null)
		{
			Mask |= 32;
		}

		LastQueriedMask = Mask;
		return Mask;
	}

	/**
	 * Observe that a locally constructed pawn has not been queried.
	 *
	 * @Kind Observe
	 * @Covers Actor.PawnControllerAndLocalControlQueries
	 * @Inputs a pawn whose query has not run
	 * @Return true when LastQueriedMask is 0
	 * @Boundary local construct
	 */
	UFUNCTION()
	bool DefaultZero()
	{
		return LastQueriedMask == 0;
	}
}
/** @end */
/**
 * @begin point-damage
 * @summary The PointDamage BlueprintOverride recording the amount, hit location and bone name. C++ applies point damage and verifies all four recorded values by path.
 * @topic Actor
 */
UCLASS()
class ATestActorPointDamage : AActor
{
	UPROPERTY()
	int EventCallCount = 0;

	UPROPERTY()
	float LastFloatValue = 0.0;

	UPROPERTY()
	FVector LastVectorValue = FVector::ZeroVector;

	UPROPERTY()
	FName LastNameValue;

	/**
	 * WorldStory: the point damage override records the amount, location and bone.
	 *
	 * @Kind WorldStory
	 * @Covers Actor.PointDamage
	 * @Inputs the damage amount, its type, the hit geometry, the bone, the shot
	 * direction, the instigator, the causer and the full hit result
	 * @Return LastFloatValue 42, LastVectorValue (100, 200, 300), LastNameValue spine_01, EventCallCount 1
	 * @Param Damage the amount of damage applied
	 * @Param DamageType the type of damage applied
	 * @Param HitLocation where the hit landed
	 * @Param HitNormal the surface normal at the hit
	 * @Param HitComponent the component that was hit
	 * @Param BoneName the bone that was hit
	 * @Param ShotFromDirection the direction the shot came from
	 * @Param InstigatedBy the controller that instigated the damage
	 * @Param DamageCauser the actor that caused the damage
	 * @Param HitInfo the full hit result
	 */
	UFUNCTION(BlueprintOverride)
	void PointDamage(float Damage, const UDamageType DamageType, FVector HitLocation,
		FVector HitNormal, UPrimitiveComponent HitComponent, FName BoneName,
		FVector ShotFromDirection, AController InstigatedBy,
		AActor DamageCauser, FHitResult HitInfo)
	{
		LastFloatValue = Damage;
		LastVectorValue = HitLocation;
		LastNameValue = BoneName;
		EventCallCount += 1;
	}

	/**
	 * Observe that a locally constructed actor has received no damage.
	 *
	 * @Kind Observe
	 * @Covers Actor.PointDamage
	 * @Inputs an actor that has not been damaged
	 * @Return true when the count is 0, the value is 0, the vector is zero and the name is empty
	 * @Boundary local construct
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (EventCallCount != 0)
		{
			return false;
		}
		if (LastFloatValue != 0.0)
		{
			return false;
		}
		if (!LastVectorValue.Equals(FVector::ZeroVector))
		{
			return false;
		}
		return LastNameValue.IsNone();
	}
}
/** @end */
/**
 * @begin radial-damage
 * @summary The RadialDamage BlueprintOverride recording the amount and the blast origin. C++ applies radial damage and verifies the recorded values by path. The sphere root is sized in the class defaults.
 * @topic Actor
 */
UCLASS()
class UTestActorRadialDamageSphere : USphereComponent
{
}

UCLASS()
class ATestActorRadialDamage : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	UTestActorRadialDamageSphere DamageSphere;

	UPROPERTY()
	int EventCallCount = 0;

	UPROPERTY()
	float LastFloatValue = 0.0;

	UPROPERTY()
	FVector LastVectorValue = FVector::ZeroVector;

	ATestActorRadialDamage()
	{
		DamageSphere.SetSphereRadius(64.0f);
	}

	/**
	 * WorldStory: the radial damage override records the amount and the blast origin.
	 *
	 * @Kind WorldStory
	 * @Covers Actor.RadialDamage
	 * @Inputs the damage amount, its type, the blast origin, the hit result, the
	 * instigator and the causer
	 * @Return LastFloatValue 24, LastVectorValue the actor location, EventCallCount 1
	 * @Param DamageReceived the amount of damage applied
	 * @Param DamageType the type of damage applied
	 * @Param Origin where the blast originated
	 * @Param HitInfo the full hit result
	 * @Param InstigatedBy the controller that instigated the damage
	 * @Param DamageCauser the actor that caused the damage
	 */
	UFUNCTION(BlueprintOverride)
	void RadialDamage(float DamageReceived, const UDamageType DamageType, FVector Origin,
		FHitResult HitInfo, AController InstigatedBy, AActor DamageCauser)
	{
		LastFloatValue = DamageReceived;
		LastVectorValue = Origin;
		EventCallCount += 1;
	}

	/**
	 * Observe that a locally constructed actor has received no damage.
	 *
	 * @Kind Observe
	 * @Covers Actor.RadialDamage
	 * @Inputs an actor that has not been damaged
	 * @Return true when the count is 0, the value is 0, the vector is zero and the sphere is null
	 * @Boundary local construct
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (EventCallCount != 0)
		{
			return false;
		}
		if (LastFloatValue != 0.0)
		{
			return false;
		}
		if (!LastVectorValue.Equals(FVector::ZeroVector))
		{
			return false;
		}
		return DamageSphere == nullptr;
	}
}
/** @end */
/**
 * @begin receive-destroyed
 * @summary The Destroyed BlueprintOverride counting how many times the engine dispatched it. C++ verifies the count is 1 after the actor is destroyed.
 * @topic Actor
 */
UCLASS()
class ATestActorReceiveDestroyed : AActor
{
	UPROPERTY()
	int EventCallCount = 0;

	/**
	 * WorldStory: Destroyed counts each dispatch.
	 *
	 * @Kind WorldStory
	 * @Covers Actor.ReceiveDestroyed
	 * @Inputs none
	 * @Return EventCallCount == 1 after the actor is destroyed
	 */
	UFUNCTION(BlueprintOverride)
	void Destroyed()
	{
		EventCallCount += 1;
	}

	/**
	 * Observe that a locally constructed actor has not been destroyed.
	 *
	 * @Kind Observe
	 * @Covers Actor.ReceiveDestroyed
	 * @Inputs an actor that has not been destroyed
	 * @Return true when EventCallCount is 0
	 * @Boundary local construct
	 */
	UFUNCTION()
	bool DefaultZero()
	{
		return EventCallCount == 0;
	}
}
/** @end */
/**
 * @begin receive-end-play
 * @summary The EndPlay BlueprintOverride counting how many times the engine dispatched it. C++ verifies the count is 1 after a destroy or end of play.
 * @topic Actor
 */
UCLASS()
class ATestActorReceiveEndPlay : AActor
{
	UPROPERTY()
	int EventCallCount = 0;

	/**
	 * WorldStory: EndPlay counts each dispatch.
	 *
	 * @Kind WorldStory
	 * @Covers Actor.ReceiveEndPlay
	 * @Inputs the end play reason supplied by the engine
	 * @Return EventCallCount == 1 after a destroy or end of play
	 * @Param Reason why the actor is ending play
	 */
	UFUNCTION(BlueprintOverride)
	void EndPlay(EEndPlayReason Reason)
	{
		EventCallCount += 1;
	}

	/**
	 * Observe that a locally constructed actor has not ended play.
	 *
	 * @Kind Observe
	 * @Covers Actor.ReceiveEndPlay
	 * @Inputs an actor that has not ended play
	 * @Return true when EventCallCount is 0
	 * @Boundary local construct
	 */
	UFUNCTION()
	bool DefaultZero()
	{
		return EventCallCount == 0;
	}
}
/** @end */
/**
 * @begin receive-end-play-reason
 * @summary The EndPlay BlueprintOverride recording the reason it was given. C++ verifies the count and that the reason came through as Destroyed.
 * @topic Actor
 */
UCLASS()
class ATestActorReceiveEndPlayReason : AActor
{
	UPROPERTY()
	int EventCallCount = 0;

	UPROPERTY()
	EEndPlayReason LastReason = EEndPlayReason::Quit;

	/**
	 * WorldStory: EndPlay records the reason and counts the dispatch.
	 *
	 * @Kind WorldStory
	 * @Covers Actor.ReceiveEndPlayReason
	 * @Inputs the end play reason supplied by the engine
	 * @Return EventCallCount 1 and LastReason set to Destroyed
	 * @Param Reason why the actor is ending play
	 */
	UFUNCTION(BlueprintOverride)
	void EndPlay(EEndPlayReason Reason)
	{
		LastReason = Reason;
		EventCallCount += 1;
	}

	/**
	 * Observe that a locally constructed actor keeps its declared defaults.
	 *
	 * @Kind Observe
	 * @Covers Actor.ReceiveEndPlayReason
	 * @Inputs an actor that has not ended play
	 * @Return true when the count is 0 and the reason is still Quit
	 * @Boundary declared defaults
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (EventCallCount != 0)
		{
			return false;
		}
		return LastReason == EEndPlayReason::Quit;
	}
}
/** @end */
/**
 * @begin reset
 * @summary The OnReset override writing a new value and counting the dispatch. C++ verifies both by path. Nothing changes until the reset is requested.
 * @topic Actor
 */
UCLASS()
class ATestActorReset : AActor
{
	UPROPERTY()
	int EventCallCount = 0;

	UPROPERTY()
	int ResetValue = 3;

	/**
	 * WorldStory: the reset override rewrites the value and counts the dispatch.
	 *
	 * @Kind WorldStory
	 * @Covers Actor.Reset
	 * @Inputs none
	 * @Return EventCallCount 1 and ResetValue 7
	 */
	UFUNCTION(BlueprintOverride)
	void OnReset()
	{
		ResetValue = 7;
		EventCallCount += 1;
	}

	/**
	 * Observe that a locally constructed actor keeps its declared defaults.
	 *
	 * @Kind Observe
	 * @Covers Actor.Reset
	 * @Inputs an actor that has not been reset
	 * @Return true when the count is 0 and the value is still 3
	 * @Boundary declared defaults
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (EventCallCount != 0)
		{
			return false;
		}
		return ResetValue == 3;
	}
}
/** @end */
/**
 * @begin spawn-actor-invalid-class-throws-exception
 * @summary SpawnActor called with a null class, which must raise a script exception at runtime. C++ compiles this actor and then invokes the entrypoint expecting the exception, so this is a runtime exception oracle rather than a.
 * @topic Actor
 */
UCLASS()
class ATestActorSpawnInvalidClass : AActor
{
	/**
	 * The throwing entrypoint: SpawnActor with a null class raises at runtime. C++
	 * invokes this and expects the exception; no observer calls it.
	 *
	 * @Kind Action
	 * @Covers Actor.SpawnActorInvalidClassThrowsException
	 * @Inputs none
	 * @Return nothing; throws before it can return
	 */
	UFUNCTION()
	void RunSpawnInvalidClassTest()
	{
		AActor Spawned = SpawnActor(nullptr, FVector::ZeroVector, FRotator::ZeroRotator, FName("InvalidSpawn"));
	}
}
/** @end */
/**
 * @begin spawn-parameters-drive-transform-typed-and-deferred-spawns
 * @summary FActorSpawnParameters driving typed, deferred, world and persistent spawns. C++ verifies the result code is 1 after the owner, transform and tag checks. The deferred spawn writes a tag onto the actor before it is.
 * @topic Actor
 */
UCLASS()
class ASpawnParametersTargetActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY()
	int32 TargetTag = 0;
}

UCLASS()
class ASpawnParametersSourceActor : AActor
{
	UPROPERTY()
	int32 SpawnParametersResult = 0;

	/**
	 * WorldStory: BeginPlay spawns a target through each parameter-driven syntax,
	 * checking the owner, the transform and the deferred tag write as it goes.
	 *
	 * @Kind WorldStory
	 * @Covers Actor.SpawnParametersDriveTransform
	 * @Inputs none
	 * @Return SpawnParametersResult 1 on success; 10 through 70 naming the step that failed
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		FActorSpawnParameters Parameters;
		Parameters.Name = FName("SpawnParametersTarget");
		Parameters.Owner = this;
		Parameters.NameMode = ESpawnActorNameMode::Requested;
		Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Parameters.SetbDeferConstruction(true);

		FTransform SpawnTransform = FTransform(FRotator::ZeroRotator, FVector(125.0, 250.0, 375.0), FVector::OneVector);
		ASpawnParametersTargetActor Spawned = ASpawnParametersTargetActor::Spawn(SpawnTransform, Parameters);
		if (Spawned == nullptr)
		{
			SpawnParametersResult = 10;
			return;
		}
		if (Spawned.GetOwner() != this)
		{
			SpawnParametersResult = 20;
			return;
		}
		Spawned.TargetTag = 42;
		FinishSpawningActor(Spawned, SpawnTransform);
		if (!Spawned.GetActorLocation().Equals(FVector(125.0, 250.0, 375.0)))
		{
			SpawnParametersResult = 30;
			return;
		}
		if (Spawned.TargetTag != 42)
		{
			SpawnParametersResult = 40;
			return;
		}

		FActorSpawnParameters GlobalParameters = Parameters;
		GlobalParameters.Name = FName("GlobalSpawnParametersTarget");
		GlobalParameters.SetbDeferConstruction(false);
		AActor GlobalSpawned = SpawnActor(ASpawnParametersTargetActor::StaticClass(), SpawnTransform, GlobalParameters);
		if (GlobalSpawned == nullptr || GlobalSpawned.GetOwner() != this)
		{
			SpawnParametersResult = 50;
			return;
		}

		FActorSpawnParameters WorldParameters;
		WorldParameters.Name = FName("WorldSpawnParametersTarget");
		WorldParameters.Owner = this;
		AActor WorldSpawned = GetWorld().SpawnActor(ASpawnParametersTargetActor::StaticClass(), SpawnTransform, WorldParameters);
		if (WorldSpawned == nullptr || WorldSpawned.GetOwner() != this)
		{
			SpawnParametersResult = 60;
			return;
		}

		FActorSpawnParameters PersistentParameters;
		PersistentParameters.Name = FName("PersistentSpawnParametersTarget");
		PersistentParameters.Owner = this;
		AActor PersistentSpawned = SpawnPersistentActor(ASpawnParametersTargetActor::StaticClass(), SpawnTransform, PersistentParameters);
		SpawnParametersResult = PersistentSpawned != nullptr && PersistentSpawned.GetOwner() == this ? 1 : 70;
	}

	/**
	 * Observe that a locally constructed source has no result recorded.
	 *
	 * @Kind Observe
	 * @Covers Actor.SpawnParametersDriveTransform
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when SpawnParametersResult is 0
	 * @Boundary local construct
	 */
	UFUNCTION()
	bool DefaultZero()
	{
		return SpawnParametersResult == 0;
	}
}
/** @end */
/**
 * @begin tick
 * @summary A Tick override counting dispatches and storing the last frame delta. C++ ticks the world manually and verifies the count and the delta.
 * @topic Actor
 */
UCLASS()
class ATestActorTick : AActor
{
	UPROPERTY()
	int EventCallCount = 0;

	UPROPERTY()
	float LastDeltaTime = 0.0f;

	/**
	 * WorldStory: Tick counts each dispatch and keeps the delta it was given.
	 *
	 * @Kind WorldStory
	 * @Covers Actor.Tick
	 * @Inputs the frame delta
	 * @Return EventCallCount at least 5 and LastDeltaTime greater than 0 after manual ticks
	 * @Param DeltaTime the frame delta
	 */
	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaTime)
	{
		EventCallCount += 1;
		LastDeltaTime = DeltaTime;
	}

	/**
	 * Observe that a locally constructed actor has not ticked.
	 *
	 * @Kind Observe
	 * @Covers Actor.Tick
	 * @Inputs an actor that has not been ticked
	 * @Return true when the count is 0 and the delta is 0
	 * @Boundary local construct
	 */
	UFUNCTION()
	bool DefaultZero()
	{
		if (EventCallCount != 0)
		{
			return false;
		}
		return LastDeltaTime == 0.0f;
	}
}
/** @end */
/**
 * @begin tick-registered-dispatch
 * @summary A Tick override reached through the world tick manager rather than a manual tick. C++ dispatches a world tick and verifies the count and the delta.
 * @topic Actor
 */
UCLASS()
class ATestActorTickRegisteredDispatch : AActor
{
	UPROPERTY()
	int EventCallCount = 0;

	UPROPERTY()
	float LastDeltaTime = 0.0f;

	/**
	 * WorldStory: a world tick dispatch reaches this override, which counts it and
	 * keeps the delta.
	 *
	 * @Kind WorldStory
	 * @Covers Actor.TickRegisteredDispatch
	 * @Inputs the frame delta
	 * @Return EventCallCount at least 1 and LastDeltaTime greater than 0 after a dispatch
	 * @Param DeltaTime the frame delta
	 */
	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaTime)
	{
		EventCallCount += 1;
		LastDeltaTime = DeltaTime;
	}

	/**
	 * Observe that a locally constructed actor has not ticked.
	 *
	 * @Kind Observe
	 * @Covers Actor.TickRegisteredDispatch
	 * @Inputs an actor that has not been ticked
	 * @Return true when the count is 0 and the delta is 0
	 * @Boundary local construct
	 */
	UFUNCTION()
	bool DefaultZero()
	{
		if (EventCallCount != 0)
		{
			return false;
		}
		return LastDeltaTime == 0.0f;
	}
}
/** @end */
/**
 * @begin timer-actor-destroy-stops-callbacks
 * @summary A looping timer on an actor, whose callbacks must stop once the actor is destroyed. C++ verifies the timer was active before the destroy and that the callback count stayed at zero throughout.
 * @topic Actor
 */
UCLASS()
class ACoverageTimerDestroyCleanupActor : AActor
{
	UPROPERTY()
	int CallbackCount = 0;

	UPROPERTY()
	bool bTimerActiveBeforeDestroy = false;

	FTimerHandle DestroyCleanupHandle;

	/**
	 * Count each timer callback and print the running total.
	 *
	 * @Kind EventHandler
	 * @Covers Actor.TimerActorDestroyStopsCallbacks
	 * @Inputs none
	 * @Return CallbackCount incremented once per callback
	 */
	UFUNCTION()
	void CleanupCallback()
	{
		CallbackCount++;
		UKismetSystemLibrary::PrintString("CleanupCallback executed, count: " + CallbackCount, true, true, FLinearColor::LucBlue, 2.0f);
	}

	/**
	 * WorldStory: BeginPlay starts the looping timer and records that it went active.
	 *
	 * @Kind WorldStory
	 * @Covers Actor.TimerActorDestroyStopsCallbacks
	 * @Inputs none
	 * @Return bTimerActiveBeforeDestroy true
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		DestroyCleanupHandle = UKismetSystemLibrary::SetTimer(this, FName("CleanupCallback"), 0.1f, true);
		bTimerActiveBeforeDestroy = UKismetSystemLibrary::IsTimerActiveHandle(DestroyCleanupHandle);
	}

	/**
	 * Observe that a locally constructed actor has no count and no timer state.
	 *
	 * @Kind Observe
	 * @Covers Actor.TimerActorDestroyStopsCallbacks
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when the count is 0 and the flag is clear
	 * @Boundary local construct
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (CallbackCount != 0)
		{
			return false;
		}
		return !bTimerActiveBeforeDestroy;
	}
}
/** @end */
