/**
 * @summary World and game-instance subsystem lifecycle.
 * @topic Unreal, World, GameHost, Positive
 */

/**
 * @begin lifecycle
 * @summary A UScriptGameInstanceSubsystem subclass whose Initialize and Deinitialize overrides must bind. C++ compiles the module with a full reload and verifies the routing through TObjectPtr. The observers cover the handle.
 */
UCLASS()
class UTestGameInstanceLifecycleTracker : UScriptGameInstanceSubsystem
{
	// WorldStory: Initialize binds as the subsystem starts up.
	UFUNCTION(BlueprintOverride)
	void Initialize()
	{
	}

	// WorldStory: Deinitialize binds as the subsystem shuts down.
	UFUNCTION(BlueprintOverride)
	void Deinitialize()
	{
	}

	// Observe that an unset handle of this type is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		UTestGameInstanceLifecycleTracker Unset;
		return Unset == nullptr;
	}

	// Observe that assigning one handle to another aliases them.
	UFUNCTION()
	bool AssignAliases(UTestGameInstanceLifecycleTracker Second)
	{
		UTestGameInstanceLifecycleTracker First;
		First = Second;
		return First == Second;
	}
}
/** @end */

/**
 * @begin actor-access
 * @summary A world subsystem whose Tick reads the persistent level's actor list, plus an empty actor class. C++ compiles the module with a full reload and verifies the routing through TObjectPtr. The observers cover the handle.
 */
UCLASS()
class UTestWorldActorWatcher : UScriptWorldSubsystem
{
	// WorldStory: Tick walks the persistent level's actor list.
	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaTime)
	{
		GetWorld().GetPersistentLevel().GetActors().Num();
	}

	// Observe that unset handles of both types are null.
	UFUNCTION()
	bool DefaultHandlesNull()
	{
		UTestWorldActorWatcher Watcher;
		ATestWorldSubsystemActorAccessActor Actor;

		if (Watcher != nullptr)
		{
			return false;
		}
		return Actor == nullptr;
	}

	// Observe that assigning one handle to another aliases them for both types.
	UFUNCTION()
	bool AssignAliases(UTestWorldActorWatcher SecondWatcher, ATestWorldSubsystemActorAccessActor SecondActor)
	{
		UTestWorldActorWatcher FirstWatcher;
		ATestWorldSubsystemActorAccessActor FirstActor;
		FirstWatcher = SecondWatcher;
		FirstActor = SecondActor;

		if (FirstWatcher != SecondWatcher)
		{
			return false;
		}
		return FirstActor == SecondActor;
	}
}

// The empty actor class that C++ also compiles alongside the subsystem.
UCLASS()
class ATestWorldSubsystemActorAccessActor : AActor
{
}
/** @end */

/**
 * @begin lifecycle-lifecycle
 * @summary A UScriptWorldSubsystem subclass whose Initialize and Deinitialize overrides must bind. C++ compiles the module with a full reload and verifies the routing through TObjectPtr. The observers cover the handle semantics: an.
 */
UCLASS()
class UTestWorldLifecycleTracker : UScriptWorldSubsystem
{
	// WorldStory: Initialize binds as the subsystem starts up.
	UFUNCTION(BlueprintOverride)
	void Initialize()
	{
	}

	// WorldStory: Deinitialize binds as the subsystem shuts down.
	UFUNCTION(BlueprintOverride)
	void Deinitialize()
	{
	}

	// Observe that an unset handle of this type is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		UTestWorldLifecycleTracker Unset;
		return Unset == nullptr;
	}

	// Observe that assigning one handle to another aliases them.
	UFUNCTION()
	bool AssignAliases(UTestWorldLifecycleTracker Second)
	{
		UTestWorldLifecycleTracker First;
		First = Second;
		return First == Second;
	}
}
/** @end */

/**
 * @begin tick
 * @summary A UScriptWorldSubsystem subclass whose Tick override must bind. C++ compiles the module with a full reload and verifies the routing through TObjectPtr. The observers cover the handle semantics: an unset handle is null.
 */
UCLASS()
class UTestWorldTicker : UScriptWorldSubsystem
{
	// WorldStory: Tick binds as the subsystem is ticked.
	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaTime)
	{
	}

	// Observe that an unset handle of this type is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		UTestWorldTicker Unset;
		return Unset == nullptr;
	}

	// Observe that assigning one handle to another aliases them.
	UFUNCTION()
	bool AssignAliases(UTestWorldTicker Second)
	{
		UTestWorldTicker First;
		First = Second;
		return First == Second;
	}
}
/** @end */
