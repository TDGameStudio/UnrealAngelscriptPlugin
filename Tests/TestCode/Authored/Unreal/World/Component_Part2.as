/**
 * @version v1
 * @summary Component fixture suite part 2 split from Component.as.
 * @topic Unreal
 * @topic World
 */
/**
 * @begin component-collision-event-dispatch
 * @summary A sphere component whose hit and overlap delegates are bound in BeginPlay, with each handler recording a count and whether the payload matched the values C++ broadcast. The observers cover the local-construct default and.
 * @topic Component
 */
UCLASS()
class ACoveragePhysicsComponentCollisionEventActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USphereComponent Sphere;

	UPROPERTY()
	int ComponentHitCount = 0;

	UPROPERTY()
	int ComponentBeginOverlapCount = 0;

	UPROPERTY()
	int ComponentEndOverlapCount = 0;

	UPROPERTY()
	bool ComponentDelegatesBound = false;

	UPROPERTY()
	bool HitPayloadMatched = false;

	UPROPERTY()
	bool BeginOverlapPayloadMatched = false;

	UPROPERTY()
	bool EndOverlapPayloadMatched = false;

	/**
	 * WorldStory: enable collision and bind all three delegates on the sphere.
	 *
	 * @Kind WorldStory
	 * @Covers Component.CollisionEventDispatch
	 * @Inputs a default-attached USphereComponent
	 * @Return ComponentDelegatesBound true
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Sphere.SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Sphere.SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Block);
		Sphere.SetGenerateOverlapEvents(true);
		Sphere.SetNotifyRigidBodyCollision(true);

		Sphere.OnComponentHit.AddUFunction(this, FName("OnComponentHitEvent"));
		Sphere.OnComponentBeginOverlap.AddUFunction(this, FName("OnComponentBeginOverlapEvent"));
		Sphere.OnComponentEndOverlap.AddUFunction(this, FName("OnComponentEndOverlapEvent"));
		ComponentDelegatesBound = true;
	}

	/**
	 * Record a hit and whether every payload field matched what C++ broadcast.
	 *
	 * @Kind EventHandler
	 * @Covers Component.CollisionEventDispatch
	 * @Inputs the hit delegate payload
	 * @Return ComponentHitCount incremented; HitPayloadMatched set from the payload
	 * @Param HitComponent the component that was hit
	 * @Param OtherActor the other actor in the hit
	 * @Param OtherComp the other component in the hit
	 * @Param NormalImpulse the impulse, expected to be (0, 2, 0)
	 * @Param Hit the hit result, expected to be blocking at (10, 20, 30)
	 */
	UFUNCTION()
	void OnComponentHitEvent(UPrimitiveComponent HitComponent, AActor OtherActor, UPrimitiveComponent OtherComp, FVector NormalImpulse, const FHitResult& Hit)
	{
		ComponentHitCount += 1;
		HitPayloadMatched =
			HitComponent == Sphere
			&& OtherActor != nullptr
			&& OtherComp != nullptr
			&& Hit.GetbBlockingHit()
			&& NormalImpulse.Equals(FVector(0.0f, 2.0f, 0.0f), 0.01f)
			&& Hit.ImpactPoint.Equals(FVector(10.0f, 20.0f, 30.0f), 0.01f)
			&& Hit.BoneName == FName("CoverageComponentHitBone");
	}

	/**
	 * Record a begin overlap and whether every payload field matched.
	 *
	 * @Kind EventHandler
	 * @Covers Component.CollisionEventDispatch
	 * @Inputs the begin overlap delegate payload
	 * @Return ComponentBeginOverlapCount incremented; BeginOverlapPayloadMatched set from the payload
	 * @Param OverlappedComponent the component that was overlapped
	 * @Param OtherActor the other actor in the overlap
	 * @Param OtherComp the other component in the overlap
	 * @Param OtherBodyIndex the body index, expected to be 17
	 * @Param bFromSweep whether the overlap came from a sweep, expected true
	 * @Param SweepResult the sweep result, expected blocking at (4, 5, 6)
	 */
	UFUNCTION()
	void OnComponentBeginOverlapEvent(UPrimitiveComponent OverlappedComponent, AActor OtherActor, UPrimitiveComponent OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
	{
		ComponentBeginOverlapCount += 1;
		BeginOverlapPayloadMatched =
			OverlappedComponent == Sphere
			&& OtherActor != nullptr
			&& OtherComp != nullptr
			&& OtherBodyIndex == 17
			&& bFromSweep
			&& SweepResult.GetbBlockingHit()
			&& SweepResult.Location.Equals(FVector(4.0f, 5.0f, 6.0f), 0.01f);
	}

	/**
	 * Record an end overlap and whether every payload field matched.
	 *
	 * @Kind EventHandler
	 * @Covers Component.CollisionEventDispatch
	 * @Inputs the end overlap delegate payload
	 * @Return ComponentEndOverlapCount incremented; EndOverlapPayloadMatched set from the payload
	 * @Param OverlappedComponent the component that was overlapped
	 * @Param OtherActor the other actor in the overlap
	 * @Param OtherComp the other component in the overlap
	 * @Param OtherBodyIndex the body index, expected to be 19
	 */
	UFUNCTION()
	void OnComponentEndOverlapEvent(UPrimitiveComponent OverlappedComponent, AActor OtherActor, UPrimitiveComponent OtherComp, int32 OtherBodyIndex)
	{
		ComponentEndOverlapCount += 1;
		EndOverlapPayloadMatched =
			OverlappedComponent == Sphere
			&& OtherActor != nullptr
			&& OtherComp != nullptr
			&& OtherBodyIndex == 19;
	}

	/**
	 * Observe that a locally constructed actor holds no counts and no matches.
	 *
	 * @Kind Observe
	 * @Covers Component.CollisionEventDispatch
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when all counts are 0, all flags clear and Sphere is null
	 * @Boundary null default component
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (ComponentHitCount != 0)
		{
			return false;
		}
		if (ComponentBeginOverlapCount != 0)
		{
			return false;
		}
		if (ComponentEndOverlapCount != 0)
		{
			return false;
		}
		if (ComponentDelegatesBound)
		{
			return false;
		}
		if (HitPayloadMatched)
		{
			return false;
		}
		if (BeginOverlapPayloadMatched)
		{
			return false;
		}
		if (EndOverlapPayloadMatched)
		{
			return false;
		}
		return Sphere == nullptr;
	}

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.CollisionEventDispatch
	 * @Inputs this actor plus a second actor
	 * @Return true when this holds one matched hit and the other holds none
	 * @Param Second the other actor, expected to stay at zero
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(ACoveragePhysicsComponentCollisionEventActor Second)
	{
		if (Second == nullptr)
		{
			throw("ComponentCollisionEventDispatch setup: required Second is null");
		}
		ComponentHitCount = 1;
		HitPayloadMatched = true;

		if (ComponentHitCount != 1)
		{
			return false;
		}
		if (!HitPayloadMatched)
		{
			return false;
		}
		if (Second.ComponentHitCount != 0)
		{
			return false;
		}
		return !Second.HitPayloadMatched;
	}
}
/** @end */
/**
 * @begin component-destruction
 * @summary A component destroyed from the owning actor's Tick. C++ verifies WasDestroyed by path. The observers cover the local-construct default and copy independence.
 * @topic Component
 */
UCLASS()
class UCoverageDestructionComponent : UActorComponent
{
}

UCLASS()
class ACoverageComponentDestructionActor : AActor
{
	UPROPERTY(DefaultComponent)
	UCoverageDestructionComponent TestComp;

	UPROPERTY()
	bool WasDestroyed = false;

	/**
	 * WorldStory: the first Tick destroys the component and records that it did.
	 *
	 * @Kind WorldStory
	 * @Covers Component.Destruction
	 * @Inputs the default-attached component
	 * @Return WasDestroyed true once the component has been destroyed
	 * @Param DeltaTime the frame delta, unused
	 */
	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaTime)
	{
		if (TestComp != nullptr && !TestComp.IsBeingDestroyed())
		{
			TestComp.DestroyComponent();
			WasDestroyed = true;
		}
	}

	/**
	 * Observe that a locally constructed actor has not destroyed anything.
	 *
	 * @Kind Observe
	 * @Covers Component.Destruction
	 * @Inputs an actor that has not ticked
	 * @Return true when the flag is clear and TestComp is null
	 * @Boundary null default component
	 */
	UFUNCTION()
	bool DefaultFalse()
	{
		if (WasDestroyed)
		{
			return false;
		}
		return TestComp == nullptr;
	}

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.Destruction
	 * @Inputs this actor plus a second actor
	 * @Return true when this is flagged and the other is not
	 * @Param Second the other actor, expected to stay unflagged
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(ACoverageComponentDestructionActor Second)
	{
		if (Second == nullptr)
		{
			throw("ComponentDestruction setup: required Second is null");
		}
		WasDestroyed = true;

		if (!WasDestroyed)
		{
			return false;
		}
		return !Second.WasDestroyed;
	}
}
/** @end */
/**
 * @begin component-destruction-callbacks-and-state
 * @summary A component whose EndPlay records the destruction state, driven by an explicit DestroyProbeComponent action on the owning actor. C++ verifies the two flags and the EndPlay count. The observers cover the local-construct.
 * @topic Component
 */
UCLASS()
class UCoverageDestroyStateComponent : UActorComponent
{
	UPROPERTY()
	int EndPlayCount = 0;

	UPROPERTY()
	bool DestroyingDuringEndPlay = false;

	/**
	 * WorldStory: EndPlay records that the component is already being destroyed.
	 *
	 * @Kind WorldStory
	 * @Covers Component.DestructionCallbacksAndState
	 * @Inputs the end play reason supplied by the engine
	 * @Return EndPlayCount incremented and DestroyingDuringEndPlay set from IsBeingDestroyed
	 * @Param EndPlayReason why the component is ending play
	 */
	UFUNCTION(BlueprintOverride)
	void EndPlay(EEndPlayReason EndPlayReason)
	{
		EndPlayCount++;
		DestroyingDuringEndPlay = IsBeingDestroyed();
	}
}

UCLASS()
class ACoverageComponentDestructionStateActor : AActor
{
	UPROPERTY(DefaultComponent)
	UCoverageDestroyStateComponent DestroyProbe;

	UPROPERTY()
	bool DestroyCallCompleted = false;

	UPROPERTY()
	bool BeingDestroyedAfterCall = false;

	/**
	 * Destroy the probe component and record the state it entered.
	 *
	 * @Kind Action
	 * @Covers Component.DestructionCallbacksAndState
	 * @Inputs none
	 * @Return DestroyCallCompleted and BeingDestroyedAfterCall set; both stay false when the probe is null
	 */
	UFUNCTION()
	void DestroyProbeComponent()
	{
		if (DestroyProbe == nullptr)
		{
			return;
		}

		DestroyProbe.DestroyComponent();
		DestroyCallCompleted = true;
		BeingDestroyedAfterCall = DestroyProbe.IsBeingDestroyed();
	}

	/**
	 * Observe that a locally constructed actor has not destroyed anything.
	 *
	 * @Kind Observe
	 * @Covers Component.DestructionCallbacksAndState
	 * @Inputs an actor that has not run the destroy action
	 * @Return true when both flags are clear and DestroyProbe is null
	 * @Boundary null default component
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (DestroyCallCompleted)
		{
			return false;
		}
		if (BeingDestroyedAfterCall)
		{
			return false;
		}
		return DestroyProbe == nullptr;
	}

	/**
	 * Observe that the destroy action is a no-op without a probe component.
	 *
	 * @Kind Observe
	 * @Covers Component.DestructionCallbacksAndState
	 * @Inputs an actor whose probe component is null
	 * @Return true when both flags stay clear after the call
	 * @Boundary null probe
	 */
	UFUNCTION()
	bool NullProbeIsNoop()
	{
		DestroyProbeComponent();

		if (DestroyCallCompleted)
		{
			return false;
		}
		return !BeingDestroyedAfterCall;
	}
}
/** @end */
/**
 * @begin component-finding
 * @summary GetComponentByClass and GetComponentsByClass over a root, two attached scene children and one plain logic component. The CSV NegativeDiagnostic label is a heuristic: C++ compiles this actor and verifies the results by.
 * @topic Component
 */
UCLASS()
class UCoverageFindingLogicComponent : UActorComponent
{
}

UCLASS()
class ACoverageComponentFindingActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach=Root)
	USceneComponent Child1;

	UPROPERTY(DefaultComponent, Attach=Root)
	USceneComponent Child2;

	UPROPERTY(DefaultComponent)
	UCoverageFindingLogicComponent LogicComp;

	UPROPERTY()
	bool FoundSingleComponent = false;

	UPROPERTY()
	int SceneComponentCount = 0;

	/**
	 * WorldStory: BeginPlay resolves one arbitrary component and counts the scene
	 * components.
	 *
	 * @Kind WorldStory
	 * @Covers Component.Finding
	 * @Inputs four default components
	 * @Return FoundSingleComponent true and SceneComponentCount == 3
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		UActorComponent FoundComp = GetComponentByClass(UActorComponent::StaticClass());
		FoundSingleComponent = (FoundComp != nullptr);

		TArray<USceneComponent> SceneComps;
		GetComponentsByClass(USceneComponent::StaticClass(), SceneComps);
		SceneComponentCount = SceneComps.Num();
	}

	/**
	 * Observe that a locally constructed actor found nothing and has no components.
	 *
	 * @Kind Observe
	 * @Covers Component.Finding
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when the flag is clear, the count is 0 and all four handles are null
	 * @Boundary null default components
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (FoundSingleComponent)
		{
			return false;
		}
		if (SceneComponentCount != 0)
		{
			return false;
		}
		if (Root != nullptr)
		{
			return false;
		}
		if (Child1 != nullptr)
		{
			return false;
		}
		if (Child2 != nullptr)
		{
			return false;
		}
		return LogicComp == nullptr;
	}

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.Finding
	 * @Inputs this actor plus a second actor
	 * @Return true when this holds the found state and the other holds nothing
	 * @Param Second the other actor, expected to stay at zero
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(ACoverageComponentFindingActor Second)
	{
		if (Second == nullptr)
		{
			throw("ComponentFinding setup: required Second is null");
		}
		FoundSingleComponent = true;
		SceneComponentCount = 3;

		if (!FoundSingleComponent)
		{
			return false;
		}
		if (SceneComponentCount != 3)
		{
			return false;
		}
		if (Second.FoundSingleComponent)
		{
			return false;
		}
		return Second.SceneComponentCount == 0;
	}
}
/** @end */
/**
 * @begin component-finding-by-class-and-tag
 * @summary Component lookup by class and by tag across a base/derived component pair. C++ verifies the found flag and the three counts. The observers cover the local-construct default and copy independence.
 * @topic Component
 */
UCLASS()
class UCoverageFindBaseComponent : UActorComponent
{
}

/**
 * The derived component that the base-class lookup must also resolve.
 *
 * @Covers Component.FindingByClassAndTag
 * @Inputs none
 * @Return a component derived from UCoverageFindBaseComponent
 */
UCLASS()
class UCoverageFindDerivedComponent : UCoverageFindBaseComponent
{
}

UCLASS()
class ACoverageComponentFindingByClassAndTagActor : AActor
{
	UPROPERTY(DefaultComponent)
	UCoverageFindDerivedComponent DerivedA;

	UPROPERTY(DefaultComponent)
	UCoverageFindDerivedComponent DerivedB;

	UPROPERTY()
	bool GetComponentByClassFound = false;

	UPROPERTY()
	int TaggedComponentCount = 0;

	UPROPERTY()
	int TaggedQueryCount = 0;

	UPROPERTY()
	int DerivedComponentCount = 0;

	/**
	 * WorldStory: BeginPlay tags both derived components, resolves one by the base
	 * class, then counts tagged components two different ways and counts the
	 * derived components.
	 *
	 * @Kind WorldStory
	 * @Covers Component.FindingByClassAndTag
	 * @Inputs two default-attached derived components
	 * @Return GetComponentByClassFound true, TaggedComponentCount 2, TaggedQueryCount 2, DerivedComponentCount 2
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		DerivedA.ComponentTags.Add(FName("CoverageTag"));
		DerivedB.ComponentTags.Add(FName("CoverageTag"));

		UActorComponent FoundBase = GetComponentByClass(UCoverageFindBaseComponent::StaticClass());
		GetComponentByClassFound = FoundBase != nullptr;

		TArray<UActorComponent> AllComponents;
		GetComponentsByClass(UActorComponent::StaticClass(), AllComponents);
		for (UActorComponent Component : AllComponents)
		{
			if (Component.ComponentHasTag(FName("CoverageTag")))
			{
				TaggedComponentCount++;
			}
		}

		TArray<UActorComponent> TaggedComponents = GetComponentsByTag(UActorComponent::StaticClass(), FName("CoverageTag"));
		TaggedQueryCount = TaggedComponents.Num();

		TArray<UCoverageFindDerivedComponent> DerivedComponents;
		GetComponentsByClass(UCoverageFindDerivedComponent::StaticClass(), DerivedComponents);
		DerivedComponentCount = DerivedComponents.Num();
	}

	/**
	 * Observe that a locally constructed actor found nothing and has no handles.
	 *
	 * @Kind Observe
	 * @Covers Component.FindingByClassAndTag
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when the flag is clear, all counts are 0 and both handles are null
	 * @Boundary null default components
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (GetComponentByClassFound)
		{
			return false;
		}
		if (TaggedComponentCount != 0)
		{
			return false;
		}
		if (TaggedQueryCount != 0)
		{
			return false;
		}
		if (DerivedComponentCount != 0)
		{
			return false;
		}
		if (DerivedA != nullptr)
		{
			return false;
		}
		return DerivedB == nullptr;
	}

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.FindingByClassAndTag
	 * @Inputs this actor plus a second actor
	 * @Return true when this holds the found state and the other holds nothing
	 * @Param Second the other actor, expected to stay at zero
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(ACoverageComponentFindingByClassAndTagActor Second)
	{
		if (Second == nullptr)
		{
			throw("ComponentFindingByClassAndTag setup: required Second is null");
		}
		GetComponentByClassFound = true;
		TaggedComponentCount = 2;

		if (!GetComponentByClassFound)
		{
			return false;
		}
		if (TaggedComponentCount != 2)
		{
			return false;
		}
		if (Second.GetComponentByClassFound)
		{
			return false;
		}
		return Second.TaggedComponentCount == 0;
	}
}
/** @end */
/**
 * @begin component-lifecycle
 * @summary A component walking BeginPlay, Tick and EndPlay. C++ verifies LifecycleStage 2 and TickCount 2 by path. The CSV marks this NegativeDiagnostic, but the method is a lifecycle oracle rather than a compile failure: the.
 * @topic Component
 */
UCLASS()
class ULifecycleTestComponent : UActorComponent
{
	UPROPERTY()
	int LifecycleStage = 0;

	UPROPERTY()
	int TickCount = 0;

	/**
	 * WorldStory: BeginPlay advances the stage from 0 to 2.
	 *
	 * @Kind WorldStory
	 * @Covers Component.Lifecycle
	 * @Inputs none
	 * @Return LifecycleStage == 2
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		LifecycleStage = 2;
	}

	/**
	 * WorldStory: each Tick past BeginPlay increments the tick count.
	 *
	 * @Kind WorldStory
	 * @Covers Component.Lifecycle
	 * @Inputs the frame delta, unused
	 * @Return TickCount incremented once per tick while the stage is 2
	 * @Param DeltaTime the frame delta
	 */
	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaTime)
	{
		if (LifecycleStage == 2)
		{
			TickCount++;
		}
	}

	/**
	 * WorldStory: EndPlay advances the stage from 2 to 3.
	 *
	 * @Kind WorldStory
	 * @Covers Component.Lifecycle
	 * @Inputs the end play reason supplied by the engine
	 * @Return LifecycleStage == 3
	 * @Param EndPlayReason why the component is ending play
	 */
	UFUNCTION(BlueprintOverride)
	void EndPlay(EEndPlayReason EndPlayReason)
	{
		if (LifecycleStage == 2)
		{
			LifecycleStage = 3;
		}
	}
}

/**
 * The actor that hosts the lifecycle component as a default component.
 *
 * @Covers Component.Lifecycle
 * @Inputs none
 * @Return an actor carrying one ULifecycleTestComponent
 */
UCLASS()
class ACoverageComponentLifecycleActor : AActor
{
	UPROPERTY(DefaultComponent)
	ULifecycleTestComponent TestComp;
}
/** @end */
/**
 * @begin component-lifecycle-ordering
 * @summary Component BeginPlay and EndPlay each claim an incrementing order token, so C++ can compare them against the actor BeginPlay. C++ verifies that the owner was visible during BeginPlay and that both orders are greater than.
 * @topic Component
 */
UCLASS()
class UCoverageLifecycleOrderComponent : UActorComponent
{
	UPROPERTY()
	int NextOrder = 0;

	UPROPERTY()
	int BeginPlayOrder = 0;

	UPROPERTY()
	int EndPlayOrder = 0;

	UPROPERTY()
	bool bSawOwnerDuringBeginPlay = false;

	/**
	 * Claim the next order token.
	 *
	 * @Kind Helper
	 * @Covers Component.LifecycleOrdering
	 * @Inputs none
	 * @Return the next order token, starting at 1
	 */
	int ClaimOrder()
	{
		NextOrder++;
		return NextOrder;
	}

	/**
	 * WorldStory: BeginPlay claims an order token and records that the owner was
	 * already available.
	 *
	 * @Kind WorldStory
	 * @Covers Component.LifecycleOrdering
	 * @Inputs none
	 * @Return BeginPlayOrder > 0 and bSawOwnerDuringBeginPlay true
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		BeginPlayOrder = ClaimOrder();
		bSawOwnerDuringBeginPlay = GetOwner() != nullptr;
	}

	/**
	 * WorldStory: EndPlay claims the following order token.
	 *
	 * @Kind WorldStory
	 * @Covers Component.LifecycleOrdering
	 * @Inputs the end play reason supplied by the engine
	 * @Return EndPlayOrder > 0
	 * @Param EndPlayReason why the component is ending play
	 */
	UFUNCTION(BlueprintOverride)
	void EndPlay(EEndPlayReason EndPlayReason)
	{
		EndPlayOrder = ClaimOrder();
	}
}

UCLASS()
class ACoverageComponentLifecycleOrderingActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent)
	UCoverageLifecycleOrderComponent Probe;

	UPROPERTY()
	int ActorBeginPlayOrder = 0;

	/**
	 * WorldStory: the actor BeginPlay records its own position in the ordering.
	 *
	 * @Kind WorldStory
	 * @Covers Component.LifecycleOrdering
	 * @Inputs none
	 * @Return ActorBeginPlayOrder == 1 and the "ActorBeginPlayRan" tag appended
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		ActorBeginPlayOrder = 1;
		Tags.Add(FName("ActorBeginPlayRan"));
	}
}
/** @end */
/**
 * @begin component-manual-new-object-registration
 * @summary A component built with NewObject rather than declared as a default component, then tagged, activated, deactivated and called through a custom method. C++ verifies every flag. The observers cover the local-construct.
 * @topic Component
 */
UCLASS()
class UCoverageManualNewObjectComponent : UActorComponent
{
	UPROPERTY()
	int BaseValue = 29;

	/**
	 * Add an extra value onto the base value.
	 *
	 * @Kind Action
	 * @Covers Component.ManualNewObjectRegistration
	 * @Inputs an extra value to add
	 * @Return BaseValue + ExtraValue
	 * @Param ExtraValue the amount to add
	 */
	UFUNCTION()
	int AddValue(int ExtraValue)
	{
		return BaseValue + ExtraValue;
	}

	/**
	 * Observe that adding zero returns the base value unchanged.
	 *
	 * @Kind Observe
	 * @Covers Component.ManualNewObjectRegistration
	 * @Inputs a component whose BaseValue is 29
	 * @Return AddValue(0)
	 * @Boundary zero extra value
	 */
	UFUNCTION()
	int AddValueZeroBoundary()
	{
		return AddValue(0);
	}
}

UCLASS()
class ACoverageComponentManualNewObjectActor : AActor
{
	UPROPERTY()
	UCoverageManualNewObjectComponent ManualComp;

	UPROPERTY()
	bool NewObjectCreated = false;

	UPROPERTY()
	bool OwnerBeforeRegisterMatched = false;

	UPROPERTY()
	bool WorldBeforeRegisterMatched = false;

	UPROPERTY()
	bool TaggedAfterRegister = false;

	UPROPERTY()
	bool ActiveAfterActivate = false;

	UPROPERTY()
	bool InactiveAfterDeactivate = false;

	UPROPERTY()
	int CustomMethodValue = 0;

	/**
	 * WorldStory: build the component with NewObject, then walk tags, activation
	 * and the custom method.
	 *
	 * @Kind WorldStory
	 * @Covers Component.ManualNewObjectRegistration
	 * @Inputs none
	 * @Return all flags true and CustomMethodValue == 42; all stay false when NewObject fails
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		ManualComp = Cast<UCoverageManualNewObjectComponent>(NewObject(this, UCoverageManualNewObjectComponent::StaticClass(), FName("ManualNewObjectComp"), true));
		NewObjectCreated = ManualComp != nullptr;
		if (ManualComp == nullptr)
		{
			return;
		}

		OwnerBeforeRegisterMatched = ManualComp.GetOwner() == this;
		WorldBeforeRegisterMatched = ManualComp.GetWorld() == GetWorld();
		ManualComp.ComponentTags.Add(FName("ManualNewObject"));

		TaggedAfterRegister = ManualComp.ComponentHasTag(FName("ManualNewObject"));

		ManualComp.Activate(true);
		ActiveAfterActivate = ManualComp.IsActive();

		ManualComp.Deactivate();
		InactiveAfterDeactivate = !ManualComp.IsActive();

		CustomMethodValue = ManualComp.AddValue(13);
	}

	/**
	 * Observe that a locally constructed actor has no component and no flags set.
	 *
	 * @Kind Observe
	 * @Covers Component.ManualNewObjectRegistration
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when ManualComp is null, all flags are clear and the value is 0
	 * @Boundary null default component
	 */
	UFUNCTION()
	bool DefaultNull()
	{
		if (ManualComp != nullptr)
		{
			return false;
		}
		if (NewObjectCreated)
		{
			return false;
		}
		if (OwnerBeforeRegisterMatched)
		{
			return false;
		}
		if (WorldBeforeRegisterMatched)
		{
			return false;
		}
		if (TaggedAfterRegister)
		{
			return false;
		}
		if (ActiveAfterActivate)
		{
			return false;
		}
		if (InactiveAfterDeactivate)
		{
			return false;
		}
		return CustomMethodValue == 0;
	}
}
/** @end */
/**
 * @begin component-registration-and-activation
 * @summary A component created at runtime with Create, then activated and deactivated. The CSV NegativeDiagnostic label is a heuristic: C++ compiles this actor and verifies the flags by path, so this is a value oracle. The.
 * @topic Component
 */
UCLASS()
class UCoverageRuntimeLogicComponent : UActorComponent
{
	UPROPERTY()
	int Value = 17;
}

UCLASS()
class ACoverageComponentRegistrationActivationActor : AActor
{
	UPROPERTY()
	UCoverageRuntimeLogicComponent RuntimeComp;

	UPROPERTY()
	bool RegisteredAfterCreate = false;

	UPROPERTY()
	bool ActiveAfterActivate = false;

	UPROPERTY()
	bool InactiveAfterDeactivate = false;

	UPROPERTY()
	bool OwnerMatched = false;

	UPROPERTY()
	bool WorldMatched = false;

	/**
	 * WorldStory: create the component at runtime, walk activation, then confirm
	 * the owner and world it landed in.
	 *
	 * @Kind WorldStory
	 * @Covers Component.RegistrationAndActivation
	 * @Inputs none
	 * @Return all five flags true
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		RuntimeComp = UCoverageRuntimeLogicComponent::Create(this, FName("RuntimeComp"));
		RegisteredAfterCreate = RuntimeComp != nullptr;

		RuntimeComp.Activate(true);
		ActiveAfterActivate = RuntimeComp.IsActive();

		RuntimeComp.Deactivate();
		InactiveAfterDeactivate = !RuntimeComp.IsActive();

		OwnerMatched = RuntimeComp.GetOwner() == this;
		WorldMatched = RuntimeComp.GetWorld() == GetWorld();
	}

	/**
	 * Observe that a locally constructed actor has no component and no flags set.
	 *
	 * @Kind Observe
	 * @Covers Component.RegistrationAndActivation
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when RuntimeComp is null and all flags are clear
	 * @Boundary null runtime component
	 */
	UFUNCTION()
	bool DefaultNull()
	{
		if (RuntimeComp != nullptr)
		{
			return false;
		}
		if (RegisteredAfterCreate)
		{
			return false;
		}
		if (ActiveAfterActivate)
		{
			return false;
		}
		if (InactiveAfterDeactivate)
		{
			return false;
		}
		if (OwnerMatched)
		{
			return false;
		}
		return !WorldMatched;
	}

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.RegistrationAndActivation
	 * @Inputs this actor plus a second actor
	 * @Return true when this is flagged and the other stays null and unflagged
	 * @Param Second the other actor, expected to stay at its defaults
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(ACoverageComponentRegistrationActivationActor Second)
	{
		if (Second == nullptr)
		{
			throw("ComponentRegistrationAndActivation setup: required Second is null");
		}
		RegisteredAfterCreate = true;

		if (!RegisteredAfterCreate)
		{
			return false;
		}
		if (Second.RegisteredAfterCreate)
		{
			return false;
		}
		return Second.RuntimeComp == nullptr;
	}
}
/** @end */
/**
 * @begin component-runtime-tick-interval-control
 * @summary Component tick interval and enable state driven at runtime. C++ verifies the flags and the three intervals. The observers cover the local-construct default and copy independence.
 * @topic Component
 */
UCLASS()
class UCoverageRuntimeTickIntervalComponent : UActorComponent
{
	UPROPERTY()
	int TickCount = 0;

	/**
	 * Count every tick the component receives.
	 *
	 * @Kind WorldStory
	 * @Covers Component.RuntimeTickIntervalControl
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
class ACoverageComponentRuntimeTickIntervalActor : AActor
{
	UPROPERTY(DefaultComponent)
	UCoverageRuntimeTickIntervalComponent TickComp;

	UPROPERTY()
	bool InitiallyDisabled = false;

	UPROPERTY()
	bool EnabledAfterToggle = false;

	UPROPERTY()
	bool DisabledAfterToggle = false;

	UPROPERTY()
	float InitialInterval = 0.0f;

	UPROPERTY()
	float UpdatedInterval = 0.0f;

	UPROPERTY()
	float SecondUpdatedInterval = 0.0f;

	/**
	 * WorldStory: BeginPlay reads the starting state, moves the interval twice, then
	 * re-enables ticking.
	 *
	 * @Kind WorldStory
	 * @Covers Component.RuntimeTickIntervalControl
	 * @Inputs a default-attached ticking component
	 * @Return InitiallyDisabled false, EnabledAfterToggle true, intervals ~0.125 then 0.25 then 0.05
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		InitiallyDisabled = !TickComp.IsComponentTickEnabled();
		InitialInterval = TickComp.GetComponentTickInterval();

		TickComp.SetComponentTickInterval(0.25f);
		UpdatedInterval = TickComp.GetComponentTickInterval();

		TickComp.SetComponentTickInterval(0.05f);
		SecondUpdatedInterval = TickComp.GetComponentTickInterval();

		TickComp.SetComponentTickEnabled(true);
		EnabledAfterToggle = TickComp.IsComponentTickEnabled();
	}

	/**
	 * Disable ticking at runtime and record that it took effect.
	 *
	 * @Kind Action
	 * @Covers Component.RuntimeTickIntervalControl
	 * @Inputs none
	 * @Return DisabledAfterToggle set from the tick-enabled state after disabling
	 */
	UFUNCTION()
	void DisableRuntimeTick()
	{
		TickComp.SetComponentTickEnabled(false);
		DisabledAfterToggle = !TickComp.IsComponentTickEnabled();
	}

	/**
	 * Observe that a locally constructed actor has no intervals and no flags set.
	 *
	 * @Kind Observe
	 * @Covers Component.RuntimeTickIntervalControl
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when all flags are clear, all intervals are 0 and TickComp is null
	 * @Boundary null default component
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (InitiallyDisabled)
		{
			return false;
		}
		if (EnabledAfterToggle)
		{
			return false;
		}
		if (DisabledAfterToggle)
		{
			return false;
		}
		if (InitialInterval != 0.0f)
		{
			return false;
		}
		if (UpdatedInterval != 0.0f)
		{
			return false;
		}
		if (SecondUpdatedInterval != 0.0f)
		{
			return false;
		}
		return TickComp == nullptr;
	}

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.RuntimeTickIntervalControl
	 * @Inputs this actor plus a second actor
	 * @Return true when this holds the toggled state and the other stays at zero
	 * @Param Second the other actor, expected to stay at its defaults
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(ACoverageComponentRuntimeTickIntervalActor Second)
	{
		if (Second == nullptr)
		{
			throw("ComponentRuntimeTickIntervalControl setup: required Second is null");
		}
		EnabledAfterToggle = true;
		UpdatedInterval = 0.25f;

		if (!EnabledAfterToggle)
		{
			return false;
		}
		if (UpdatedInterval != 0.25f)
		{
			return false;
		}
		if (Second.EnabledAfterToggle)
		{
			return false;
		}
		return Second.UpdatedInterval == 0.0f;
	}
}
/** @end */
/**
 * @begin component-tags
 * @summary ComponentTags.Add followed by ComponentHasTag and a tag count. C++ verifies the three results by path. The observers cover the local-construct default and copy independence.
 * @topic Component
 */
UCLASS()
class UCoverageTagsComponent : UActorComponent
{
}

UCLASS()
class ACoverageComponentTagsActor : AActor
{
	UPROPERTY(DefaultComponent)
	UCoverageTagsComponent TestComp;

	UPROPERTY()
	bool HasTestTag = false;

	UPROPERTY()
	bool HasOtherTag = false;

	UPROPERTY()
	int TagCount = 0;

	/**
	 * WorldStory: BeginPlay adds two tags, then queries one present tag, one absent
	 * tag and the resulting count.
	 *
	 * @Kind WorldStory
	 * @Covers Component.Tags
	 * @Inputs a default-attached component
	 * @Return HasTestTag true, HasOtherTag false, TagCount == 2
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		TestComp.ComponentTags.Add(FName("TestTag"));
		TestComp.ComponentTags.Add(FName("AnotherTag"));

		HasTestTag = TestComp.ComponentHasTag(FName("TestTag"));
		HasOtherTag = TestComp.ComponentHasTag(FName("OtherTag"));
		TagCount = TestComp.ComponentTags.Num();
	}

	/**
	 * Observe that a locally constructed actor holds no tags and no component.
	 *
	 * @Kind Observe
	 * @Covers Component.Tags
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when both flags are clear, the count is 0 and TestComp is null
	 * @Boundary null default component
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (HasTestTag)
		{
			return false;
		}
		if (HasOtherTag)
		{
			return false;
		}
		if (TagCount != 0)
		{
			return false;
		}
		return TestComp == nullptr;
	}

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.Tags
	 * @Inputs this actor plus a second actor
	 * @Return true when this holds the tagged state and the other stays at its defaults
	 * @Param Second the other actor, expected to stay at its defaults
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(ACoverageComponentTagsActor Second)
	{
		if (Second == nullptr)
		{
			throw("ComponentTags setup: required Second is null");
		}
		HasTestTag = true;
		TagCount = 2;

		if (!HasTestTag)
		{
			return false;
		}
		if (TagCount != 2)
		{
			return false;
		}
		if (Second.HasTestTag)
		{
			return false;
		}
		if (Second.TagCount != 0)
		{
			return false;
		}
		return !Second.HasOtherTag;
	}
}
/** @end */
