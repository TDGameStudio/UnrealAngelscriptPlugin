/**
 * @summary Component fixture suite part 7 split from Component.as.
 * @topic Unreal, World, GameTest
 */

/**
 * @begin timer-component-callbacks-run-on-owner-world
 * @summary A timer owned by a component, driven and snapshotted from the owning actor. The CSV NegativeDiagnostic label is a heuristic: C++ compiles this and verifies the flags by path after a pause and snapshot, so this is a value.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class UCoverageTimerRuntimeComponent : UActorComponent
{
	UPROPERTY()
	int ComponentCallCount = 0;

	UPROPERTY()
	bool bActiveAfterSetup = false;

	UPROPERTY()
	bool bPausedStoppedCallbacks = false;

	FTimerHandle ComponentHandle;

	// Count each timer callback the component receives.
	UFUNCTION()
	void ComponentCallback()
	{
		ComponentCallCount++;
	}

	// Start the repeating component timer and record whether it went active.
	UFUNCTION()
	void ConfigureComponentTimer()
	{
		ComponentHandle = UKismetSystemLibrary::SetTimer(this, FName("ComponentCallback"), 0.1f, true);
		bActiveAfterSetup = UKismetSystemLibrary::IsTimerActiveHandle(ComponentHandle);
	}

	// Pause the component timer.
	UFUNCTION()
	void PauseComponentTimer()
	{
		UKismetSystemLibrary::PauseTimerHandle(ComponentHandle);
	}

	// Record whether the timer is currently paused.
	UFUNCTION()
	void MarkPausedResult()
	{
		bPausedStoppedCallbacks = UKismetSystemLibrary::IsTimerPausedHandle(ComponentHandle);
	}

	// Clear the component timer.
	UFUNCTION()
	void ClearComponentTimer()
	{
		UKismetSystemLibrary::ClearAndInvalidateTimerHandle(ComponentHandle);
	}
}

UCLASS()
class ACoverageTimerComponentOwnerActor : AActor
{
	UPROPERTY(DefaultComponent)
	UCoverageTimerRuntimeComponent TimerComponent;

	UPROPERTY()
	bool bComponentSetupComplete = false;

	UPROPERTY()
	bool bComponentPausedStoppedCallbacks = false;

	UPROPERTY()
	int ObservedComponentCallCount = 0;

	/*
	 * WorldStory: BeginPlay starts the component timer and records that setup
	 * completed.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		TimerComponent.ConfigureComponentTimer();
		bComponentSetupComplete = TimerComponent.bActiveAfterSetup;
	}

	// Pause the component timer from the owning actor.
	UFUNCTION()
	void PauseComponentTimerFromOwner()
	{
		TimerComponent.PauseComponentTimer();
	}

	// Copy the component's timer state and callback count onto this actor.
	UFUNCTION()
	void SnapshotComponentTimerState()
	{
		TimerComponent.MarkPausedResult();
		bComponentPausedStoppedCallbacks = TimerComponent.bPausedStoppedCallbacks;
		ObservedComponentCallCount = TimerComponent.ComponentCallCount;
	}

	// Clear the component timer from the owning actor.
	UFUNCTION()
	void ClearComponentTimerFromOwner()
	{
		TimerComponent.ClearComponentTimer();
	}

	// Observe that a locally constructed actor has no flags, no count and no component.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (bComponentSetupComplete)
		{
			return false;
		}
		if (bComponentPausedStoppedCallbacks)
		{
			return false;
		}
		if (ObservedComponentCallCount != 0)
		{
			return false;
		}
		return TimerComponent == nullptr;
	}

	// Observe that writing this actor leaves another actor untouched.
	UFUNCTION()
	bool CopyIndependence(ACoverageTimerComponentOwnerActor Second)
	{
		if (Second == nullptr)
		{
			throw("TimerComponentCallbacksRunOnOwnerWorld setup: required Second is null");
		}
		bComponentSetupComplete = true;
		ObservedComponentCallCount = 3;

		if (!bComponentSetupComplete)
		{
			return false;
		}
		if (ObservedComponentCallCount != 3)
		{
			return false;
		}
		if (Second.bComponentSetupComplete)
		{
			return false;
		}
		return Second.ObservedComponentCallCount == 0;
	}
}
/** @end */

/**
 * @begin timer-destroyed-component-stops-callbacks
 * @summary A component that owns a timer, destroyed to confirm its callbacks stop. C++ verifies the active flag before the destroy and the destroyed flag afterwards. The observers cover the declared defaults and copy independence.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class UCoverageTimerDestroyableComponent : UActorComponent
{
	UPROPERTY()
	int CallbackCount = 0;

	UPROPERTY()
	bool bTimerActiveBeforeDestroy = false;

	FTimerHandle DestroyedComponentHandle;

	// Count each timer callback the component receives.
	UFUNCTION()
	void CallbackAfterDestroy()
	{
		CallbackCount++;
	}

	// Start the repeating timer and record whether it went active.
	UFUNCTION()
	void ConfigureTimer()
	{
		DestroyedComponentHandle = UKismetSystemLibrary::SetTimer(this, FName("CallbackAfterDestroy"), 0.1f, true);
		bTimerActiveBeforeDestroy = UKismetSystemLibrary::IsTimerActiveHandle(DestroyedComponentHandle);
	}
}

UCLASS()
class ACoverageTimerDestroyedComponentOwner : AActor
{
	UPROPERTY(DefaultComponent)
	UCoverageTimerDestroyableComponent DestroyableComponent;

	UPROPERTY()
	bool bComponentTimerActiveBeforeDestroy = false;

	UPROPERTY()
	bool bComponentDestroyed = false;

	UPROPERTY()
	int ObservedCallbackCount = -1;

	/*
	 * WorldStory: BeginPlay configures the component timer and records that it was
	 * active.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		DestroyableComponent.ConfigureTimer();
		bComponentTimerActiveBeforeDestroy = DestroyableComponent.bTimerActiveBeforeDestroy;
	}

	// Destroy the component that owns the timer.
	UFUNCTION()
	void DestroyTimerComponent()
	{
		DestroyableComponent.DestroyComponent();
		bComponentDestroyed = DestroyableComponent.IsBeingDestroyed();
	}

	// Copy the component's callback count onto this actor.
	UFUNCTION()
	void SnapshotDestroyedComponent()
	{
		ObservedCallbackCount = DestroyableComponent.CallbackCount;
	}

	// Observe that a locally constructed actor keeps its declared defaults.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (bComponentTimerActiveBeforeDestroy)
		{
			return false;
		}
		if (bComponentDestroyed)
		{
			return false;
		}
		if (ObservedCallbackCount != -1)
		{
			return false;
		}
		return DestroyableComponent == nullptr;
	}

	// Observe that writing this actor leaves another actor untouched.
	UFUNCTION()
	bool CopyIndependence(ACoverageTimerDestroyedComponentOwner Second)
	{
		if (Second == nullptr)
		{
			throw("TimerDestroyedComponentStopsCallbacks setup: required Second is null");
		}
		bComponentDestroyed = true;
		ObservedCallbackCount = 0;

		if (!bComponentDestroyed)
		{
			return false;
		}
		if (ObservedCallbackCount != 0)
		{
			return false;
		}
		if (Second.bComponentDestroyed)
		{
			return false;
		}
		return Second.ObservedCallbackCount == -1;
	}
}
/** @end */
