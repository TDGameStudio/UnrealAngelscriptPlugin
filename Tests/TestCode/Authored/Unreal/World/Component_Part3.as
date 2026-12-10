/**
 * @summary Component fixture suite part 3 split from Component.as.
 * @topic Unreal, World, GameTest
 */

/**
 * @begin component-tick-configuration-and-prerequisites
 * @summary Tick prerequisites added and removed against both a component and an actor, alongside the starting tick-enabled state. C++ verifies the four flags and then sets the interval and tick group itself. The observers cover the.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class UCoverageTickConfigComponent : UActorComponent
{
	UPROPERTY()
	int TickCount = 0;

	// Count every tick the component receives.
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

	/*
	 * WorldStory: BeginPlay records the starting tick state, adds a component and an
	 * actor prerequisite, then removes the component prerequisite again.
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

	// Observe that a locally constructed actor has no flags and no components.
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

	// Observe that writing this actor leaves another actor untouched.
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
 * @topic BeginPlay
 */
UCLASS()
class UTickControlComponent : UActorComponent
{
	UPROPERTY()
	int TickCount = 0;

	UPROPERTY()
	float AccumulatedTime = 0.0f;

	// Count every tick and accumulate the elapsed time.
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

	// WorldStory: BeginPlay records that the component still has ticking enabled.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		if (TestComp.IsComponentTickEnabled())
		{
			DisableTickCount = 1;
		}
	}

	// WorldStory: once the component has ticked three times, disable its ticking.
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
 * @topic Deferred
 */
UCLASS()
class UTestComponentLifecycleExactTickProbe : UActorComponent
{
	UPROPERTY()
	int TickCount = 0;

	// Count every tick dispatch.
	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaSeconds)
	{
		TickCount += 1;
	}

	// Observe that a locally constructed probe has not ticked.
	UFUNCTION()
	bool ProbeDefaultZero()
	{
		return TickCount == 0;
	}

	// Observe that writing this probe leaves another probe untouched.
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

	// Observe that a locally constructed actor has no probe component.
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
 */
UCLASS()
class ATestActorCreateComponent : AActor
{
	// Create the dynamic root scene component for C++.
	UFUNCTION()
	USceneComponent CreateDynamicRootForCpp()
	{
		return Cast<USceneComponent>(CreateComponent(USceneComponent::StaticClass(), FName("DynamicRoot")));
	}

	// Create the dynamic child scene component for C++.
	UFUNCTION()
	USceneComponent CreateDynamicChildForCpp()
	{
		return Cast<USceneComponent>(CreateComponent(USceneComponent::StaticClass(), FName("DynamicChild")));
	}

	// Create the dynamic billboard component for C++.
	UFUNCTION()
	UBillboardComponent CreateDynamicBillboardForCpp()
	{
		return Cast<UBillboardComponent>(CreateComponent(UBillboardComponent::StaticClass(), FName("DynamicBillboard")));
	}

	// Create another named scene component for C++.
	UFUNCTION()
	USceneComponent CreateNamedSceneForCpp()
	{
		return Cast<USceneComponent>(CreateComponent(USceneComponent::StaticClass(), FName("CppReturnedNamedScene")));
	}

	// Look up the dynamic root by name for C++.
	UFUNCTION()
	UActorComponent FindDynamicRootForCpp()
	{
		return GetComponent(USceneComponent::StaticClass(), FName("DynamicRoot"));
	}

	// Look up the dynamic billboard by name for C++.
	UFUNCTION()
	UActorComponent FindDynamicBillboardForCpp()
	{
		return GetComponent(UBillboardComponent::StaticClass(), FName("DynamicBillboard"));
	}

	/*
	 * Look up the dynamic billboard under a type it does not have, which must not
	 * resolve.
	 */
	UFUNCTION()
	UActorComponent FindDynamicBillboardAsWrongTypeForCpp()
	{
		return GetComponent(UStaticMeshComponent::StaticClass(), FName("DynamicBillboard"));
	}

	// Observe that nothing resolves before any component has been created.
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
 * @topic BeginPlay
 */
UCLASS()
class UCustomLogicComponent : UActorComponent
{
	UPROPERTY()
	int CustomValue = 42;

	UPROPERTY()
	FString CustomName = "TestComponent";

	// Double the custom value.
	UFUNCTION()
	int GetDoubledValue()
	{
		return CustomValue * 2;
	}

	// Observe that the default custom value doubles to 84.
	UFUNCTION()
	int GetDoubledValueDefault()
	{
		return GetDoubledValue();
	}

	// Observe that a zeroed custom value doubles to zero.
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

	/*
	 * WorldStory: BeginPlay copies the value and name off the component and calls
	 * its doubling method.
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

	// Observe that a locally constructed actor has retrieved nothing.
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
 * @topic BeginPlay
 */
UCLASS()
class UCustomSceneComponent : USceneComponent
{
	UPROPERTY()
	float CustomRadius = 100.0f;

	UPROPERTY()
	FLinearColor CustomColor = FLinearColor::Red;

	// Compute the circular area from the custom radius.
	UFUNCTION()
	float GetArea()
	{
		return 3.14159f * CustomRadius * CustomRadius;
	}

	// Observe that a zeroed radius yields a zero area.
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

	/*
	 * WorldStory: BeginPlay copies the radius and colour off the component and calls
	 * its area method.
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

	// Observe that a locally constructed actor has retrieved nothing.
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
 * @topic Deferred
 */
UCLASS()
class UTestComponentLifecycleDestroyProbe : UActorComponent
{
	// Destroy this component and report that the call completed.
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

	// Observe that a locally constructed actor has no probe component.
	UFUNCTION()
	bool DefaultProbeNull()
	{
		return Probe == nullptr;
	}

	// Observe that a second instance keeps its own independent null probe.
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
 * @topic Deferred
 */
UCLASS()
class UTestComponentLifecycleEndPlayProbe : UActorComponent
{
	UPROPERTY()
	int EndPlayCount = 0;

	UPROPERTY()
	EEndPlayReason LastReason = EEndPlayReason::Quit;

	// WorldStory: EndPlay records how many times it ran and the reason supplied.
	UFUNCTION(BlueprintOverride)
	void EndPlay(EEndPlayReason Reason)
	{
		EndPlayCount += 1;
		LastReason = Reason;
	}

	// Observe that a locally constructed probe has not ended play.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (EndPlayCount != 0)
		{
			return false;
		}
		return LastReason == EEndPlayReason::Quit;
	}

	// Observe that writing this probe leaves another probe untouched.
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

// The actor that hosts the EndPlay probe as a default component.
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
 * @topic BeginPlay, Deferred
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

	// Count each triggered action the bindings deliver.
	UFUNCTION()
	void OnAction(FInputActionValue ActionValue, float32 ElapsedTime, float32 TriggeredTime, const UInputAction SourceAction)
	{
		StartedCount += 1;
	}

	// Receive a debug key binding without recording anything.
	UFUNCTION()
	void OnDebug(FKey Key, FInputActionValue ActionValue)
	{
	}

	/*
	 * WorldStory: build an enhanced input component, install all three binding
	 * kinds, then clear them again.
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

	// Observe that a locally constructed actor has no action and no flags set.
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

	// Observe that writing this actor leaves another actor untouched.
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
 * @topic BeginPlay, Deferred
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

	// WorldStory: bind all four actor delegates and all four sphere delegates.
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

	// Count an actor begin overlap broadcast.
	UFUNCTION()
	void HandleActorBeginOverlap(AActor OverlappedActor, AActor OtherActor)
	{
		ActorBeginOverlapCount += 1;
	}

	// Count an actor hit broadcast.
	UFUNCTION()
	void HandleActorHit(AActor SelfActor, AActor OtherActor, FVector NormalImpulse, const FHitResult& Hit)
	{
		ActorHitCount += 1;
	}

	// Count an actor click broadcast.
	UFUNCTION()
	void HandleActorClicked(AActor TouchedActor, FKey ButtonPressed)
	{
		ActorClickCount += 1;
	}

	// Count an actor release broadcast.
	UFUNCTION()
	void HandleActorReleased(AActor TouchedActor, FKey ButtonReleased)
	{
		ActorReleaseCount += 1;
	}

	// Count a component hit broadcast.
	UFUNCTION()
	void HandleComponentHit(UPrimitiveComponent HitComponent, AActor OtherActor, UPrimitiveComponent OtherComp, FVector NormalImpulse, const FHitResult& Hit)
	{
		ComponentHitCount += 1;
	}

	// Count a component begin overlap broadcast.
	UFUNCTION()
	void HandleComponentBeginOverlap(UPrimitiveComponent OverlappedComponent, AActor OtherActor, UPrimitiveComponent OtherComp, int OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
	{
		ComponentBeginOverlapCount += 1;
	}

	// Count a component click broadcast.
	UFUNCTION()
	void HandleComponentClicked(UPrimitiveComponent TouchedComponent, FKey ButtonPressed)
	{
		ComponentClickCount += 1;
	}

	// Count a component release broadcast.
	UFUNCTION()
	void HandleComponentReleased(UPrimitiveComponent TouchedComponent, FKey ButtonReleased)
	{
		ComponentReleaseCount += 1;
	}

	// Observe that a locally constructed actor holds no counts and no component.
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

	// Observe that writing this actor leaves another actor untouched.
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
 * @topic Deferred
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

	// Observe that a locally constructed actor has none of the four components.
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

	// Observe that a second instance keeps its own independent null handles.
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
