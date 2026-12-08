/**
 * @version v1
 * @summary Component fixture suite part 3 split from Component.as.
 * @topic Unreal
 * @topic World
 */
/**
 * @begin component-tick-configuration-and-prerequisites
 * @summary Tick prerequisites added and removed against both a component and an actor, alongside the starting tick-enabled state. C++ verifies the four flags and then sets the interval and tick group itself. The observers cover the.
 * @topic Component
 */
UCLASS()
class UCoverageTickConfigComponent : UActorComponent
{
	UPROPERTY()
	int TickCount = 0;

	/**
	 * Count every tick the component receives.
	 *
	 * @Kind WorldStory
	 * @Covers Component.TickConfigurationAndPrerequisites
	 * @Inputs the frame delta, unused
	 * @Return TickCount incremented once per tick
	 * @Param DeltaTime the frame delta
	 */
	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaTime)
	{
		TickCount++;
	}
}

UCLASS()
class UCoverageTickDisabledComponent : UActorComponent
{
}

UCLASS()
class ACoverageComponentTickConfigurationActor : AActor
{
	UPROPERTY(DefaultComponent)
	UCoverageTickConfigComponent TickComp;

	UPROPERTY(DefaultComponent)
	UCoverageTickDisabledComponent DisabledComp;

	UPROPERTY()
	bool StartTickEnabled = false;

	UPROPERTY()
	bool ComponentPrereqAdded = false;

	UPROPERTY()
	bool ActorPrereqAdded = false;

	UPROPERTY()
	bool ComponentPrereqRemoved = false;

	/**
	 * WorldStory: BeginPlay records the starting tick state, adds a component and an
	 * actor prerequisite, then removes the component prerequisite again.
	 *
	 * @Kind WorldStory
	 * @Covers Component.TickConfigurationAndPrerequisites
	 * @Inputs two default components
	 * @Return all four flags true
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		StartTickEnabled = TickComp.IsComponentTickEnabled();

		TickComp.AddTickPrerequisiteComponent(DisabledComp);
		ComponentPrereqAdded = true;

		TickComp.AddTickPrerequisiteActor(this);
		ActorPrereqAdded = true;

		TickComp.RemoveTickPrerequisiteComponent(DisabledComp);
		ComponentPrereqRemoved = true;
	}

	/**
	 * Observe that a locally constructed actor has no flags and no components.
	 *
	 * @Kind Observe
	 * @Covers Component.TickConfigurationAndPrerequisites
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when all flags are clear and both components are null
	 * @Boundary null default components
	 */
	UFUNCTION()
	bool DefaultFalse()
	{
		if (StartTickEnabled)
		{
			return false;
		}
		if (ComponentPrereqAdded)
		{
			return false;
		}
		if (ActorPrereqAdded)
		{
			return false;
		}
		if (ComponentPrereqRemoved)
		{
			return false;
		}
		if (TickComp != nullptr)
		{
			return false;
		}
		return DisabledComp == nullptr;
	}

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.TickConfigurationAndPrerequisites
	 * @Inputs this actor plus a second actor
	 * @Return true when this holds the flags and the other stays clear
	 * @Param Second the other actor, expected to stay at its defaults
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(ACoverageComponentTickConfigurationActor Second)
	{
		if (Second == nullptr)
		{
			throw("ComponentTickConfigurationAndPrerequisites setup: required Second is null");
		}
		StartTickEnabled = true;
		ComponentPrereqAdded = true;

		if (!StartTickEnabled)
		{
			return false;
		}
		if (!ComponentPrereqAdded)
		{
			return false;
		}
		if (Second.StartTickEnabled)
		{
			return false;
		}
		return !Second.ComponentPrereqAdded;
	}
}
/** @end */
/**
 * @begin component-tick-control
 * @summary Component ticking disabled once the component has ticked three times. C++ verifies DisableTickCount 2 by path. Nothing is recorded until BeginPlay and Tick have run.
 * @topic Component
 */
UCLASS()
class UTickControlComponent : UActorComponent
{
	UPROPERTY()
	int TickCount = 0;

	UPROPERTY()
	float AccumulatedTime = 0.0f;

	/**
	 * Count every tick and accumulate the elapsed time.
	 *
	 * @Kind WorldStory
	 * @Covers Component.TickControl
	 * @Inputs the frame delta
	 * @Return TickCount incremented and AccumulatedTime grown by the delta
	 * @Param DeltaTime the frame delta
	 */
	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaTime)
	{
		TickCount++;
		AccumulatedTime += DeltaTime;
	}
}

UCLASS()
class ACoverageComponentTickControlActor : AActor
{
	UPROPERTY(DefaultComponent)
	UTickControlComponent TestComp;

	UPROPERTY()
	int DisableTickCount = 0;

	/**
	 * WorldStory: BeginPlay records that the component still has ticking enabled.
	 *
	 * @Kind WorldStory
	 * @Covers Component.TickControl
	 * @Inputs a default-attached ticking component
	 * @Return DisableTickCount == 1
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		if (TestComp.IsComponentTickEnabled())
		{
			DisableTickCount = 1;
		}
	}

	/**
	 * WorldStory: once the component has ticked three times, disable its ticking.
	 *
	 * @Kind WorldStory
	 * @Covers Component.TickControl
	 * @Inputs the frame delta, unused
	 * @Return DisableTickCount == 2 once the component has been switched off
	 * @Param DeltaTime the frame delta
	 */
	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaTime)
	{
		if (TestComp.TickCount >= 3 && DisableTickCount == 1)
		{
			TestComp.SetComponentTickEnabled(false);
			DisableTickCount = 2;
		}
	}
}
/** @end */
/**
 * @begin component-tick-dispatch-is-exact
 * @summary A component Tick override counted across an exact number of direct dispatches. C++ dispatches four ticks and compares the count against its expected value. The observers cover the local-construct defaults and copy.
 * @topic Component
 */
UCLASS()
class UTestComponentLifecycleExactTickProbe : UActorComponent
{
	UPROPERTY()
	int TickCount = 0;

	/**
	 * Count every tick dispatch.
	 *
	 * @Kind WorldStory
	 * @Covers Component.TickDispatchIsExact
	 * @Inputs the frame delta, unused
	 * @Return TickCount incremented once per dispatch
	 * @Param DeltaSeconds the frame delta
	 */
	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaSeconds)
	{
		TickCount += 1;
	}

	/**
	 * Observe that a locally constructed probe has not ticked.
	 *
	 * @Kind Observe
	 * @Covers Component.TickDispatchIsExact
	 * @Inputs a probe that has not been dispatched
	 * @Return true when TickCount is 0
	 * @Boundary local construct
	 */
	UFUNCTION()
	bool ProbeDefaultZero()
	{
		return TickCount == 0;
	}

	/**
	 * Observe that writing this probe leaves another probe untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.TickDispatchIsExact
	 * @Inputs this probe plus a second probe
	 * @Return true when this counts 4 and the other stays at 0
	 * @Param Second the other probe, expected to stay at zero
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(UTestComponentLifecycleExactTickProbe Second)
	{
		if (Second == nullptr)
		{
			throw("ComponentTickDispatchIsExact setup: required Second is null");
		}
		TickCount = 4;

		if (TickCount != 4)
		{
			return false;
		}
		return Second.TickCount == 0;
	}
}

UCLASS()
class ATestComponentLifecycleExactTick : AActor
{
	UPROPERTY(DefaultComponent)
	UTestComponentLifecycleExactTickProbe Probe;

	/**
	 * Observe that a locally constructed actor has no probe component.
	 *
	 * @Kind Observe
	 * @Covers Component.TickDispatchIsExact
	 * @Inputs an actor that has not been spawned
	 * @Return true when Probe is null
	 * @Boundary null default component
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		return Probe == nullptr;
	}
}
/** @end */
/**
 * @begin create-component
 * @summary CreateComponent returning named scene and billboard components to C++. The entrypoint names are part of the C++ contract and are kept verbatim, including the lookup with a deliberately wrong type. The observer covers the.
 * @topic Component
 */
UCLASS()
class ATestActorCreateComponent : AActor
{
	/**
	 * Create the dynamic root scene component for C++.
	 *
	 * @Kind Action
	 * @Covers Component.CreateComponent
	 * @Inputs none
	 * @Return the new scene component named DynamicRoot
	 */
	UFUNCTION()
	USceneComponent CreateDynamicRootForCpp()
	{
		return Cast<USceneComponent>(CreateComponent(USceneComponent::StaticClass(), FName("DynamicRoot")));
	}

	/**
	 * Create the dynamic child scene component for C++.
	 *
	 * @Kind Action
	 * @Covers Component.CreateComponent
	 * @Inputs none
	 * @Return the new scene component named DynamicChild
	 */
	UFUNCTION()
	USceneComponent CreateDynamicChildForCpp()
	{
		return Cast<USceneComponent>(CreateComponent(USceneComponent::StaticClass(), FName("DynamicChild")));
	}

	/**
	 * Create the dynamic billboard component for C++.
	 *
	 * @Kind Action
	 * @Covers Component.CreateComponent
	 * @Inputs none
	 * @Return the new billboard component named DynamicBillboard
	 */
	UFUNCTION()
	UBillboardComponent CreateDynamicBillboardForCpp()
	{
		return Cast<UBillboardComponent>(CreateComponent(UBillboardComponent::StaticClass(), FName("DynamicBillboard")));
	}

	/**
	 * Create another named scene component for C++.
	 *
	 * @Kind Action
	 * @Covers Component.CreateComponent
	 * @Inputs none
	 * @Return the new scene component named CppReturnedNamedScene
	 */
	UFUNCTION()
	USceneComponent CreateNamedSceneForCpp()
	{
		return Cast<USceneComponent>(CreateComponent(USceneComponent::StaticClass(), FName("CppReturnedNamedScene")));
	}

	/**
	 * Look up the dynamic root by name for C++.
	 *
	 * @Kind Observe
	 * @Covers Component.CreateComponent
	 * @Inputs none
	 * @Return the component named DynamicRoot, or null before it is created
	 */
	UFUNCTION()
	UActorComponent FindDynamicRootForCpp()
	{
		return GetComponent(USceneComponent::StaticClass(), FName("DynamicRoot"));
	}

	/**
	 * Look up the dynamic billboard by name for C++.
	 *
	 * @Kind Observe
	 * @Covers Component.CreateComponent
	 * @Inputs none
	 * @Return the component named DynamicBillboard, or null before it is created
	 */
	UFUNCTION()
	UActorComponent FindDynamicBillboardForCpp()
	{
		return GetComponent(UBillboardComponent::StaticClass(), FName("DynamicBillboard"));
	}

	/**
	 * Look up the dynamic billboard under a type it does not have, which must not
	 * resolve.
	 *
	 * @Kind Observe
	 * @Covers Component.CreateComponent
	 * @Inputs none
	 * @Return null, even after the billboard has been created
	 * @Boundary wrong type lookup
	 */
	UFUNCTION()
	UActorComponent FindDynamicBillboardAsWrongTypeForCpp()
	{
		return GetComponent(UStaticMeshComponent::StaticClass(), FName("DynamicBillboard"));
	}

	/**
	 * Observe that nothing resolves before any component has been created.
	 *
	 * @Kind Observe
	 * @Covers Component.CreateComponent
	 * @Inputs an actor on which no Create* entrypoint has run
	 * @Return true when all three lookups return null
	 * @Boundary create not yet called
	 */
	UFUNCTION()
	bool DefaultMissingNull()
	{
		if (FindDynamicRootForCpp() != nullptr)
		{
			return false;
		}
		if (FindDynamicBillboardForCpp() != nullptr)
		{
			return false;
		}
		return FindDynamicBillboardAsWrongTypeForCpp() == nullptr;
	}
}
/** @end */
/**
 * @begin custom-script-component
 * @summary A script-derived actor component carrying a value, a name and a doubling method. C++ reads the retrieved value, name and doubled value by path. The observers cover the local-construct default and the doubling method at.
 * @topic Component
 */
UCLASS()
class UCustomLogicComponent : UActorComponent
{
	UPROPERTY()
	int CustomValue = 42;

	UPROPERTY()
	FString CustomName = "TestComponent";

	/**
	 * Double the custom value.
	 *
	 * @Kind Action
	 * @Covers Component.CustomScriptComponent
	 * @Inputs none
	 * @Return CustomValue * 2
	 */
	UFUNCTION()
	int GetDoubledValue()
	{
		return CustomValue * 2;
	}

	/**
	 * Observe that the default custom value doubles to 84.
	 *
	 * @Kind Observe
	 * @Covers Component.CustomScriptComponent
	 * @Inputs a component whose CustomValue is 42
	 * @Return GetDoubledValue(), expected to be 84
	 */
	UFUNCTION()
	int GetDoubledValueDefault()
	{
		return GetDoubledValue();
	}

	/**
	 * Observe that a zeroed custom value doubles to zero.
	 *
	 * @Kind Observe
	 * @Covers Component.CustomScriptComponent
	 * @Inputs a component whose CustomValue has been set to 0
	 * @Return GetDoubledValue(), expected to be 0
	 * @Boundary zero value
	 */
	UFUNCTION()
	int GetDoubledValueZeroBoundary()
	{
		CustomValue = 0;
		return GetDoubledValue();
	}
}

UCLASS()
class ACoverageComponentCustomScriptActor : AActor
{
	UPROPERTY(DefaultComponent)
	UCustomLogicComponent CustomComp;

	UPROPERTY()
	int RetrievedValue = 0;

	UPROPERTY()
	FString RetrievedName;

	UPROPERTY()
	int DoubledValue = 0;

	/**
	 * WorldStory: BeginPlay copies the value and name off the component and calls
	 * its doubling method.
	 *
	 * @Kind WorldStory
	 * @Covers Component.CustomScriptComponent
	 * @Inputs a default-attached UCustomLogicComponent
	 * @Return RetrievedValue 42, RetrievedName "TestComponent", DoubledValue 84
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		if (CustomComp != nullptr)
		{
			RetrievedValue = CustomComp.CustomValue;
			RetrievedName = CustomComp.CustomName;
			DoubledValue = CustomComp.GetDoubledValue();
		}
	}

	/**
	 * Observe that a locally constructed actor has retrieved nothing.
	 *
	 * @Kind Observe
	 * @Covers Component.CustomScriptComponent
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when the value is 0, the name is empty and CustomComp is null
	 * @Boundary null default component
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (RetrievedValue != 0)
		{
			return false;
		}
		if (RetrievedName.Len() != 0)
		{
			return false;
		}
		if (DoubledValue != 0)
		{
			return false;
		}
		return CustomComp == nullptr;
	}
}
/** @end */
/**
 * @begin custom-script-scene-component
 * @summary A script-derived scene component carrying a radius, a colour and an area method. C++ reads the retrieved radius, colour, calculated area and validity flag by path. The observers cover the local-construct default and the.
 * @topic Component
 */
UCLASS()
class UCustomSceneComponent : USceneComponent
{
	UPROPERTY()
	float CustomRadius = 100.0f;

	UPROPERTY()
	FLinearColor CustomColor = FLinearColor::Red;

	/**
	 * Compute the circular area from the custom radius.
	 *
	 * @Kind Action
	 * @Covers Component.CustomScriptSceneComponent
	 * @Inputs none
	 * @Return pi * CustomRadius * CustomRadius
	 */
	UFUNCTION()
	float GetArea()
	{
		return 3.14159f * CustomRadius * CustomRadius;
	}

	/**
	 * Observe that a zeroed radius yields a zero area.
	 *
	 * @Kind Observe
	 * @Covers Component.CustomScriptSceneComponent
	 * @Inputs a component whose CustomRadius has been set to 0
	 * @Return GetArea(), expected to be 0
	 * @Boundary zero radius
	 */
	UFUNCTION()
	float GetAreaZeroBoundary()
	{
		CustomRadius = 0.0f;
		return GetArea();
	}
}

UCLASS()
class ACoverageSpecialCustomSceneActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	UCustomSceneComponent CustomComp;

	UPROPERTY()
	float RetrievedRadius = 0.0f;

	UPROPERTY()
	FLinearColor RetrievedColor;

	UPROPERTY()
	float CalculatedArea = 0.0f;

	UPROPERTY()
	bool CustomComponentValid = false;

	/**
	 * WorldStory: BeginPlay copies the radius and colour off the component and calls
	 * its area method.
	 *
	 * @Kind WorldStory
	 * @Covers Component.CustomScriptSceneComponent
	 * @Inputs a default-attached UCustomSceneComponent
	 * @Return RetrievedRadius 100, RetrievedColor red, CalculatedArea ~31415.9, CustomComponentValid true
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		if (CustomComp != nullptr)
		{
			CustomComponentValid = true;
			RetrievedRadius = CustomComp.CustomRadius;
			RetrievedColor = CustomComp.CustomColor;
			CalculatedArea = CustomComp.GetArea();
		}
	}

	/**
	 * Observe that a locally constructed actor has retrieved nothing.
	 *
	 * @Kind Observe
	 * @Covers Component.CustomScriptSceneComponent
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when radius and area are 0, the flag is clear and CustomComp is null
	 * @Boundary null default component
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (RetrievedRadius != 0.0f)
		{
			return false;
		}
		if (CalculatedArea != 0.0f)
		{
			return false;
		}
		if (CustomComponentValid)
		{
			return false;
		}
		return CustomComp == nullptr;
	}
}
/** @end */
/**
 * @begin destroy-component-unregisters-runtime-component
 * @summary DestroyComponent on a runtime script component, which must leave it both destroying and unregistered. C++ spawns the actor, calls DestroySelf and then inspects the probe. The observers cover the local-construct default.
 * @topic Component
 */
UCLASS()
class UTestComponentLifecycleDestroyProbe : UActorComponent
{
	/**
	 * Destroy this component and report that the call completed.
	 *
	 * @Kind Action
	 * @Covers Component.DestroyComponentUnregisters
	 * @Inputs none
	 * @Return 1
	 */
	UFUNCTION()
	int DestroySelf()
	{
		DestroyComponent();
		return 1;
	}
}

UCLASS()
class ATestComponentLifecycleDestroy : AActor
{
	UPROPERTY(DefaultComponent)
	UTestComponentLifecycleDestroyProbe Probe;

	/**
	 * Observe that a locally constructed actor has no probe component.
	 *
	 * @Kind Observe
	 * @Covers Component.DestroyComponentUnregisters
	 * @Inputs an actor that has not been spawned
	 * @Return true when Probe is null
	 * @Boundary null default component
	 */
	UFUNCTION()
	bool DefaultProbeNull()
	{
		return Probe == nullptr;
	}

	/**
	 * Observe that a second instance keeps its own independent null probe.
	 *
	 * @Kind Observe
	 * @Covers Component.DestroyComponentUnregisters
	 * @Inputs this actor plus a second actor
	 * @Return true when both probes are null
	 * @Param Second the other actor, also expected to hold a null probe
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(ATestComponentLifecycleDestroy Second)
	{
		if (Second == nullptr)
		{
			throw("DestroyComponentUnregistersRuntimeComponent setup: required Second is null");
		}
		if (Probe != nullptr)
		{
			return false;
		}
		return Second.Probe == nullptr;
	}
}
/** @end */
/**
 * @begin end-play-receives-destroyed-reason
 * @summary A component EndPlay override recording how many times it ran and the reason it last received. C++ destroys the actor and verifies the count and reason by path. The observers cover the local-construct default and copy.
 * @topic Component
 */
UCLASS()
class UTestComponentLifecycleEndPlayProbe : UActorComponent
{
	UPROPERTY()
	int EndPlayCount = 0;

	UPROPERTY()
	EEndPlayReason LastReason = EEndPlayReason::Quit;

	/**
	 * WorldStory: EndPlay records how many times it ran and the reason supplied.
	 *
	 * @Kind WorldStory
	 * @Covers Component.EndPlayReceivesDestroyedReason
	 * @Inputs the end play reason supplied by the engine
	 * @Return EndPlayCount incremented and LastReason set to the received reason
	 * @Param Reason why the component is ending play
	 */
	UFUNCTION(BlueprintOverride)
	void EndPlay(EEndPlayReason Reason)
	{
		EndPlayCount += 1;
		LastReason = Reason;
	}

	/**
	 * Observe that a locally constructed probe has not ended play.
	 *
	 * @Kind Observe
	 * @Covers Component.EndPlayReceivesDestroyedReason
	 * @Inputs a probe that has not ended play
	 * @Return true when the count is 0 and the reason is still Quit
	 * @Boundary declared default
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (EndPlayCount != 0)
		{
			return false;
		}
		return LastReason == EEndPlayReason::Quit;
	}

	/**
	 * Observe that writing this probe leaves another probe untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.EndPlayReceivesDestroyedReason
	 * @Inputs this probe plus a second probe
	 * @Return true when this holds one Destroyed end play and the other keeps its defaults
	 * @Param Second the other probe, expected to stay at its defaults
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(UTestComponentLifecycleEndPlayProbe Second)
	{
		if (Second == nullptr)
		{
			throw("EndPlayReceivesDestroyedReason setup: required Second is null");
		}
		EndPlayCount = 1;
		LastReason = EEndPlayReason::Destroyed;

		if (EndPlayCount != 1)
		{
			return false;
		}
		if (LastReason != EEndPlayReason::Destroyed)
		{
			return false;
		}
		if (Second.EndPlayCount != 0)
		{
			return false;
		}
		return Second.LastReason == EEndPlayReason::Quit;
	}
}

/**
 * The actor that hosts the EndPlay probe as a default component.
 *
 * @Covers Component.EndPlayReceivesDestroyedReason
 * @Inputs none
 * @Return an actor carrying one UTestComponentLifecycleEndPlayProbe
 */
UCLASS()
class ATestComponentLifecycleEndPlayReason : AActor
{
	UPROPERTY(DefaultComponent)
	UTestComponentLifecycleEndPlayProbe Probe;
}
/** @end */
/**
 * @begin enhanced-input-component-binding-events-and-removal
 * @summary Enhanced Input action, action-value and debug-key bindings, followed by the three Clear*Bindings calls. C++ verifies the four flags by path. The observers cover the local-construct default and copy independence.
 * @topic Component
 */
UCLASS()
class AEnhancedInputCoverageActor : AActor
{
	UPROPERTY()
	UInputAction Action;

	UPROPERTY()
	int StartedCount = 0;

	UPROPERTY()
	bool bBindingsAdded = false;

	UPROPERTY()
	bool bActionValueBindingAdded = false;

	UPROPERTY()
	bool bDebugBindingAdded = false;

	UPROPERTY()
	bool bClearRemovedBindings = false;

	/**
	 * Count each triggered action the bindings deliver.
	 *
	 * @Kind EventHandler
	 * @Covers Component.EnhancedInputComponentBindingEventsAndRemoval
	 * @Inputs the action value and trigger timings
	 * @Return StartedCount incremented once per trigger
	 * @Param ActionValue the value delivered with the action
	 * @Param ElapsedTime how long the action has been held
	 * @Param TriggeredTime how long since the trigger fired
	 * @Param SourceAction the action that fired
	 */
	UFUNCTION()
	void OnAction(FInputActionValue ActionValue, float32 ElapsedTime, float32 TriggeredTime, const UInputAction SourceAction)
	{
		StartedCount += 1;
	}

	/**
	 * Receive a debug key binding without recording anything.
	 *
	 * @Kind EventHandler
	 * @Covers Component.EnhancedInputComponentBindingEventsAndRemoval
	 * @Inputs the key and its action value
	 * @Return nothing; the binding existing is what the test observes
	 * @Param Key the debug key that was pressed
	 * @Param ActionValue the value delivered with the key
	 */
	UFUNCTION()
	void OnDebug(FKey Key, FInputActionValue ActionValue)
	{
	}

	/**
	 * WorldStory: build an enhanced input component, install all three binding
	 * kinds, then clear them again.
	 *
	 * @Kind WorldStory
	 * @Covers Component.EnhancedInputComponentBindingEventsAndRemoval
	 * @Inputs none
	 * @Return all four flags true; all stay false when either NewObject fails
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Action = Cast<UInputAction>(NewObject(this, UInputAction::StaticClass(), FName("CoverageAction"), true));
		UEnhancedInputComponent EnhancedComponent = Cast<UEnhancedInputComponent>(NewObject(this, UEnhancedInputComponent::StaticClass(), FName("CoverageEnhancedInputComponent"), true));
		if (Action == nullptr || EnhancedComponent == nullptr)
		{
			return;
		}

		FEnhancedInputActionHandlerDynamicSignature StartedDelegate;
		StartedDelegate.BindUFunction(this, FName("OnAction"));
		EnhancedComponent.BindAction(Action, ETriggerEvent::Started, StartedDelegate);
		EnhancedComponent.BindAction(Action, ETriggerEvent::Ongoing, StartedDelegate);
		EnhancedComponent.BindAction(Action, ETriggerEvent::Triggered, StartedDelegate);
		EnhancedComponent.BindAction(Action, ETriggerEvent::Completed, StartedDelegate);
		EnhancedComponent.BindAction(Action, ETriggerEvent::Canceled, StartedDelegate);
		bBindingsAdded = EnhancedComponent.HasBindings();

		EnhancedComponent.BindActionValue(Action);
		bActionValueBindingAdded = EnhancedComponent.HasBindings();

		FInputDebugKeyHandlerDynamicSignature DebugDelegate;
		DebugDelegate.BindUFunction(this, FName("OnDebug"));
		EnhancedComponent.BindDebugKey(FInputChord(EKeys::SpaceBar), EInputEvent::IE_Pressed, DebugDelegate, true);
		bDebugBindingAdded = EnhancedComponent.HasBindings();

		EnhancedComponent.ClearActionEventBindings();
		EnhancedComponent.ClearActionValueBindings();
		EnhancedComponent.ClearDebugKeyBindings();
		bClearRemovedBindings = !EnhancedComponent.HasBindings();
	}

	/**
	 * Observe that a locally constructed actor has no action and no flags set.
	 *
	 * @Kind Observe
	 * @Covers Component.EnhancedInputComponentBindingEventsAndRemoval
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when Action is null, the count is 0 and all flags are clear
	 * @Boundary local construct
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (Action != nullptr)
		{
			return false;
		}
		if (StartedCount != 0)
		{
			return false;
		}
		if (bBindingsAdded)
		{
			return false;
		}
		if (bActionValueBindingAdded)
		{
			return false;
		}
		if (bDebugBindingAdded)
		{
			return false;
		}
		return !bClearRemovedBindings;
	}

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.EnhancedInputComponentBindingEventsAndRemoval
	 * @Inputs this actor plus a second actor
	 * @Return true when this holds the bound state and the other stays at its defaults
	 * @Param Second the other actor, expected to stay at its defaults
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(AEnhancedInputCoverageActor Second)
	{
		if (Second == nullptr)
		{
			throw("EnhancedInputComponentBindingEventsAndRemoval setup: required Second is null");
		}
		bBindingsAdded = true;
		StartedCount = 1;

		if (!bBindingsAdded)
		{
			return false;
		}
		if (StartedCount != 1)
		{
			return false;
		}
		if (Second.bBindingsAdded)
		{
			return false;
		}
		if (Second.StartedCount != 0)
		{
			return false;
		}
		return Second.Action == nullptr;
	}
}
/** @end */
/**
 * @begin event-built-in-actor-and-component-instances
 * @summary AddUFunction bindings on both the actor-level and the component-level built-in overlap, hit, click and release delegates. C++ broadcasts once and compares the handler counts. The observers cover the local-construct.
 * @topic Component
 */
UCLASS()
class ACoverageEventBuiltInActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USphereComponent SphereComp;

	UPROPERTY()
	int ActorBeginOverlapCount = 0;

	UPROPERTY()
	int ActorHitCount = 0;

	UPROPERTY()
	int ActorClickCount = 0;

	UPROPERTY()
	int ActorReleaseCount = 0;

	UPROPERTY()
	int ComponentHitCount = 0;

	UPROPERTY()
	int ComponentBeginOverlapCount = 0;

	UPROPERTY()
	int ComponentClickCount = 0;

	UPROPERTY()
	int ComponentReleaseCount = 0;

	/**
	 * WorldStory: bind all four actor delegates and all four sphere delegates.
	 *
	 * @Kind WorldStory
	 * @Covers Component.BuiltInActorAndComponentEvents
	 * @Inputs a default-attached USphereComponent
	 * @Return all eight handlers bound
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		OnActorBeginOverlap.AddUFunction(this, FName("HandleActorBeginOverlap"));
		OnActorHit.AddUFunction(this, FName("HandleActorHit"));
		OnClicked.AddUFunction(this, FName("HandleActorClicked"));
		OnReleased.AddUFunction(this, FName("HandleActorReleased"));

		SphereComp.OnComponentHit.AddUFunction(this, FName("HandleComponentHit"));
		SphereComp.OnComponentBeginOverlap.AddUFunction(this, FName("HandleComponentBeginOverlap"));
		SphereComp.OnClicked.AddUFunction(this, FName("HandleComponentClicked"));
		SphereComp.OnReleased.AddUFunction(this, FName("HandleComponentReleased"));
	}

	/**
	 * Count an actor begin overlap broadcast.
	 *
	 * @Kind EventHandler
	 * @Covers Component.BuiltInActorAndComponentEvents
	 * @Inputs the overlapped actor and the other actor
	 * @Return ActorBeginOverlapCount incremented
	 * @Param OverlappedActor the actor that was overlapped
	 * @Param OtherActor the other actor in the overlap
	 */
	UFUNCTION()
	void HandleActorBeginOverlap(AActor OverlappedActor, AActor OtherActor)
	{
		ActorBeginOverlapCount += 1;
	}

	/**
	 * Count an actor hit broadcast.
	 *
	 * @Kind EventHandler
	 * @Covers Component.BuiltInActorAndComponentEvents
	 * @Inputs both actors, the impulse and the hit result
	 * @Return ActorHitCount incremented
	 * @Param SelfActor the actor that was hit
	 * @Param OtherActor the other actor in the hit
	 * @Param NormalImpulse the impulse delivered by the hit
	 * @Param Hit the hit result
	 */
	UFUNCTION()
	void HandleActorHit(AActor SelfActor, AActor OtherActor, FVector NormalImpulse, const FHitResult& Hit)
	{
		ActorHitCount += 1;
	}

	/**
	 * Count an actor click broadcast.
	 *
	 * @Kind EventHandler
	 * @Covers Component.BuiltInActorAndComponentEvents
	 * @Inputs the touched actor and the button used
	 * @Return ActorClickCount incremented
	 * @Param TouchedActor the actor that was clicked
	 * @Param ButtonPressed the key that was used
	 */
	UFUNCTION()
	void HandleActorClicked(AActor TouchedActor, FKey ButtonPressed)
	{
		ActorClickCount += 1;
	}

	/**
	 * Count an actor release broadcast.
	 *
	 * @Kind EventHandler
	 * @Covers Component.BuiltInActorAndComponentEvents
	 * @Inputs the touched actor and the button released
	 * @Return ActorReleaseCount incremented
	 * @Param TouchedActor the actor that was released
	 * @Param ButtonReleased the key that was let go
	 */
	UFUNCTION()
	void HandleActorReleased(AActor TouchedActor, FKey ButtonReleased)
	{
		ActorReleaseCount += 1;
	}

	/**
	 * Count a component hit broadcast.
	 *
	 * @Kind EventHandler
	 * @Covers Component.BuiltInActorAndComponentEvents
	 * @Inputs both components, both actors, the impulse and the hit result
	 * @Return ComponentHitCount incremented
	 * @Param HitComponent the component that was hit
	 * @Param OtherActor the other actor in the hit
	 * @Param OtherComp the other component in the hit
	 * @Param NormalImpulse the impulse delivered by the hit
	 * @Param Hit the hit result
	 */
	UFUNCTION()
	void HandleComponentHit(UPrimitiveComponent HitComponent, AActor OtherActor, UPrimitiveComponent OtherComp, FVector NormalImpulse, const FHitResult& Hit)
	{
		ComponentHitCount += 1;
	}

	/**
	 * Count a component begin overlap broadcast.
	 *
	 * @Kind EventHandler
	 * @Covers Component.BuiltInActorAndComponentEvents
	 * @Inputs both components, both actors, the body index, the sweep flag and the sweep result
	 * @Return ComponentBeginOverlapCount incremented
	 * @Param OverlappedComponent the component that was overlapped
	 * @Param OtherActor the other actor in the overlap
	 * @Param OtherComp the other component in the overlap
	 * @Param OtherBodyIndex the body index of the other component
	 * @Param bFromSweep whether the overlap came from a sweep
	 * @Param SweepResult the sweep result
	 */
	UFUNCTION()
	void HandleComponentBeginOverlap(UPrimitiveComponent OverlappedComponent, AActor OtherActor, UPrimitiveComponent OtherComp, int OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
	{
		ComponentBeginOverlapCount += 1;
	}

	/**
	 * Count a component click broadcast.
	 *
	 * @Kind EventHandler
	 * @Covers Component.BuiltInActorAndComponentEvents
	 * @Inputs the touched component and the button used
	 * @Return ComponentClickCount incremented
	 * @Param TouchedComponent the component that was clicked
	 * @Param ButtonPressed the key that was used
	 */
	UFUNCTION()
	void HandleComponentClicked(UPrimitiveComponent TouchedComponent, FKey ButtonPressed)
	{
		ComponentClickCount += 1;
	}

	/**
	 * Count a component release broadcast.
	 *
	 * @Kind EventHandler
	 * @Covers Component.BuiltInActorAndComponentEvents
	 * @Inputs the touched component and the button released
	 * @Return ComponentReleaseCount incremented
	 * @Param TouchedComponent the component that was released
	 * @Param ButtonReleased the key that was let go
	 */
	UFUNCTION()
	void HandleComponentReleased(UPrimitiveComponent TouchedComponent, FKey ButtonReleased)
	{
		ComponentReleaseCount += 1;
	}

	/**
	 * Observe that a locally constructed actor holds no counts and no component.
	 *
	 * @Kind Observe
	 * @Covers Component.BuiltInActorAndComponentEvents
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when all eight counts are 0 and SphereComp is null
	 * @Boundary null default component
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (ActorBeginOverlapCount != 0)
		{
			return false;
		}
		if (ActorHitCount != 0)
		{
			return false;
		}
		if (ActorClickCount != 0)
		{
			return false;
		}
		if (ActorReleaseCount != 0)
		{
			return false;
		}
		if (ComponentHitCount != 0)
		{
			return false;
		}
		if (ComponentBeginOverlapCount != 0)
		{
			return false;
		}
		if (ComponentClickCount != 0)
		{
			return false;
		}
		if (ComponentReleaseCount != 0)
		{
			return false;
		}
		return SphereComp == nullptr;
	}

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.BuiltInActorAndComponentEvents
	 * @Inputs this actor plus a second actor
	 * @Return true when this holds both counts and the other stays at zero
	 * @Param Second the other actor, expected to stay at zero
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(ACoverageEventBuiltInActor Second)
	{
		if (Second == nullptr)
		{
			throw("EventBuiltInActorAndComponentInstances setup: required Second is null");
		}
		ActorBeginOverlapCount = 1;
		ComponentHitCount = 1;

		if (ActorBeginOverlapCount != 1)
		{
			return false;
		}
		if (ComponentHitCount != 1)
		{
			return false;
		}
		if (Second.ActorBeginOverlapCount != 0)
		{
			return false;
		}
		return Second.ComponentHitCount == 0;
	}
}
/** @end */
/**
 * @begin four-level-attach-chain-resolves
 * @summary A four-level DefaultComponent attach chain. C++ spawns the actor and walks the parents of Root, Middle, LeafMesh and DeepLight. The observers cover the local-construct default and copy independence.
 * @topic Component
 */
UCLASS()
class AFunctionalMultiLevelActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach = Root)
	USceneComponent Middle;

	UPROPERTY(DefaultComponent, Attach = Middle)
	UStaticMeshComponent LeafMesh;

	UPROPERTY(DefaultComponent, Attach = LeafMesh)
	UPointLightComponent DeepLight;

	/**
	 * Observe that a locally constructed actor has none of the four components.
	 *
	 * @Kind Observe
	 * @Covers Component.FourLevelAttachChain
	 * @Inputs an actor that has not been spawned
	 * @Return true when all four handles are null
	 * @Boundary null default components
	 */
	UFUNCTION()
	bool DefaultComponentsNull()
	{
		if (Root != nullptr)
		{
			return false;
		}
		if (Middle != nullptr)
		{
			return false;
		}
		if (LeafMesh != nullptr)
		{
			return false;
		}
		return DeepLight == nullptr;
	}

	/**
	 * Observe that a second instance keeps its own independent null handles.
	 *
	 * @Kind Observe
	 * @Covers Component.FourLevelAttachChain
	 * @Inputs this actor plus a second actor
	 * @Return true when all eight handles are null
	 * @Param Second the other actor, also expected to hold null handles
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(AFunctionalMultiLevelActor Second)
	{
		if (Second == nullptr)
		{
			throw("FourLevelAttachChainResolves setup: required Second is null");
		}
		if (Root != nullptr)
		{
			return false;
		}
		if (Second.Root != nullptr)
		{
			return false;
		}
		if (Middle != nullptr)
		{
			return false;
		}
		if (Second.Middle != nullptr)
		{
			return false;
		}
		if (LeafMesh != nullptr)
		{
			return false;
		}
		if (Second.LeafMesh != nullptr)
		{
			return false;
		}
		if (DeepLight != nullptr)
		{
			return false;
		}
		return Second.DeepLight == nullptr;
	}
}
/** @end */
