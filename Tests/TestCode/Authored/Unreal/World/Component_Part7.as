/**
 * @version v1
 * @summary Component fixture suite part 7 split from Component.as.
 * @topic Unreal
 * @topic World
 */
/**
 * @begin timer-component-callbacks-run-on-owner-world
 * @summary A timer owned by a component, driven and snapshotted from the owning actor. The CSV NegativeDiagnostic label is a heuristic: C++ compiles this and verifies the flags by path after a pause and snapshot, so this is a value.
 * @topic Component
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

	/**
	 * Count each timer callback the component receives.
	 *
	 * @Kind EventHandler
	 * @Covers Component.TimerComponentCallbacksRunOnOwnerWorld
	 * @Inputs none
	 * @Return ComponentCallCount incremented once per callback
	 */
	UFUNCTION()
	void ComponentCallback()
	{
		ComponentCallCount++;
	}

	/**
	 * Start the repeating component timer and record whether it went active.
	 *
	 * @Kind Action
	 * @Covers Component.TimerComponentCallbacksRunOnOwnerWorld
	 * @Inputs none
	 * @Return bActiveAfterSetup set from the timer's active state
	 */
	UFUNCTION()
	void ConfigureComponentTimer()
	{
		ComponentHandle = UKismetSystemLibrary::SetTimer(this, FName("ComponentCallback"), 0.1f, true);
		bActiveAfterSetup = UKismetSystemLibrary::IsTimerActiveHandle(ComponentHandle);
	}

	/**
	 * Pause the component timer.
	 *
	 * @Kind Action
	 * @Covers Component.TimerComponentCallbacksRunOnOwnerWorld
	 * @Inputs none
	 * @Return the timer left paused
	 */
	UFUNCTION()
	void PauseComponentTimer()
	{
		UKismetSystemLibrary::PauseTimerHandle(ComponentHandle);
	}

	/**
	 * Record whether the timer is currently paused.
	 *
	 * @Kind Observe
	 * @Covers Component.TimerComponentCallbacksRunOnOwnerWorld
	 * @Inputs none
	 * @Return bPausedStoppedCallbacks set from the timer's paused state
	 */
	UFUNCTION()
	void MarkPausedResult()
	{
		bPausedStoppedCallbacks = UKismetSystemLibrary::IsTimerPausedHandle(ComponentHandle);
	}

	/**
	 * Clear the component timer.
	 *
	 * @Kind Action
	 * @Covers Component.TimerComponentCallbacksRunOnOwnerWorld
	 * @Inputs none
	 * @Return the timer handle cleared and invalidated
	 */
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

	/**
	 * WorldStory: BeginPlay starts the component timer and records that setup
	 * completed.
	 *
	 * @Kind WorldStory
	 * @Covers Component.TimerComponentCallbacksRunOnOwnerWorld
	 * @Inputs a default-attached timer component
	 * @Return bComponentSetupComplete true
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		TimerComponent.ConfigureComponentTimer();
		bComponentSetupComplete = TimerComponent.bActiveAfterSetup;
	}

	/**
	 * Pause the component timer from the owning actor.
	 *
	 * @Kind Action
	 * @Covers Component.TimerComponentCallbacksRunOnOwnerWorld
	 * @Inputs none
	 * @Return the component timer left paused
	 */
	UFUNCTION()
	void PauseComponentTimerFromOwner()
	{
		TimerComponent.PauseComponentTimer();
	}

	/**
	 * Copy the component's timer state and callback count onto this actor.
	 *
	 * @Kind Observe
	 * @Covers Component.TimerComponentCallbacksRunOnOwnerWorld
	 * @Inputs none
	 * @Return bComponentPausedStoppedCallbacks and ObservedComponentCallCount copied off the component
	 */
	UFUNCTION()
	void SnapshotComponentTimerState()
	{
		TimerComponent.MarkPausedResult();
		bComponentPausedStoppedCallbacks = TimerComponent.bPausedStoppedCallbacks;
		ObservedComponentCallCount = TimerComponent.ComponentCallCount;
	}

	/**
	 * Clear the component timer from the owning actor.
	 *
	 * @Kind Action
	 * @Covers Component.TimerComponentCallbacksRunOnOwnerWorld
	 * @Inputs none
	 * @Return the component timer handle cleared
	 */
	UFUNCTION()
	void ClearComponentTimerFromOwner()
	{
		TimerComponent.ClearComponentTimer();
	}

	/**
	 * Observe that a locally constructed actor has no flags, no count and no component.
	 *
	 * @Kind Observe
	 * @Covers Component.TimerComponentCallbacksRunOnOwnerWorld
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when both flags are clear, the count is 0 and TimerComponent is null
	 * @Boundary null default component
	 */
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

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.TimerComponentCallbacksRunOnOwnerWorld
	 * @Inputs this actor plus a second actor
	 * @Return true when this holds the snapshotted state and the other stays at zero
	 * @Param Second the other actor, expected to stay at zero
	 * @Boundary copy independence
	 */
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
 * @topic Component
 */
UCLASS()
class UCoverageTimerDestroyableComponent : UActorComponent
{
	UPROPERTY()
	int CallbackCount = 0;

	UPROPERTY()
	bool bTimerActiveBeforeDestroy = false;

	FTimerHandle DestroyedComponentHandle;

	/**
	 * Count each timer callback the component receives.
	 *
	 * @Kind EventHandler
	 * @Covers Component.TimerDestroyedComponentStopsCallbacks
	 * @Inputs none
	 * @Return CallbackCount incremented once per callback
	 */
	UFUNCTION()
	void CallbackAfterDestroy()
	{
		CallbackCount++;
	}

	/**
	 * Start the repeating timer and record whether it went active.
	 *
	 * @Kind Action
	 * @Covers Component.TimerDestroyedComponentStopsCallbacks
	 * @Inputs none
	 * @Return bTimerActiveBeforeDestroy set from the timer's active state
	 */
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

	/**
	 * WorldStory: BeginPlay configures the component timer and records that it was
	 * active.
	 *
	 * @Kind WorldStory
	 * @Covers Component.TimerDestroyedComponentStopsCallbacks
	 * @Inputs a default-attached timer component
	 * @Return bComponentTimerActiveBeforeDestroy true
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		DestroyableComponent.ConfigureTimer();
		bComponentTimerActiveBeforeDestroy = DestroyableComponent.bTimerActiveBeforeDestroy;
	}

	/**
	 * Destroy the component that owns the timer.
	 *
	 * @Kind Action
	 * @Covers Component.TimerDestroyedComponentStopsCallbacks
	 * @Inputs none
	 * @Return bComponentDestroyed set from the component's destroying state
	 */
	UFUNCTION()
	void DestroyTimerComponent()
	{
		DestroyableComponent.DestroyComponent();
		bComponentDestroyed = DestroyableComponent.IsBeingDestroyed();
	}

	/**
	 * Copy the component's callback count onto this actor.
	 *
	 * @Kind Observe
	 * @Covers Component.TimerDestroyedComponentStopsCallbacks
	 * @Inputs none
	 * @Return ObservedCallbackCount copied off the component
	 */
	UFUNCTION()
	void SnapshotDestroyedComponent()
	{
		ObservedCallbackCount = DestroyableComponent.CallbackCount;
	}

	/**
	 * Observe that a locally constructed actor keeps its declared defaults.
	 *
	 * @Kind Observe
	 * @Covers Component.TimerDestroyedComponentStopsCallbacks
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when both flags are clear, the count is -1 and the component is null
	 * @Boundary declared defaults
	 */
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

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.TimerDestroyedComponentStopsCallbacks
	 * @Inputs this actor plus a second actor
	 * @Return true when this holds the destroyed state and the other keeps its defaults
	 * @Param Second the other actor, expected to stay at its defaults
	 * @Boundary copy independence
	 */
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
