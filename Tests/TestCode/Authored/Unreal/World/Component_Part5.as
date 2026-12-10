/**
 * @summary Component fixture suite part 5 split from Component.as.
 * @topic Unreal, World, GameTest
 */

/**
 * @begin primitive-collision-events
 * @summary OnComponentBeginOverlap and OnComponentEndOverlap bound on a sphere component. C++ spawns an overlapping actor and verifies the counts and the recorded name by path. The observers cover the local-construct default and.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoveragePrimitiveCollisionEventsActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USphereComponent SphereComp;

	UPROPERTY()
	int BeginOverlapCount = 0;

	UPROPERTY()
	int EndOverlapCount = 0;

	UPROPERTY()
	FString OverlappedActorName;

	/*
	 * WorldStory: BeginPlay configures the sphere for overlaps and binds both
	 * overlap delegates.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		SphereComp.SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		SphereComp.SetCollisionProfileName(FName("OverlapAll"));
		SphereComp.SetGenerateOverlapEvents(true);
		SphereComp.SetSphereRadius(100.0f);

		SphereComp.OnComponentBeginOverlap.AddUFunction(this, FName("HandleBeginOverlap"));
		SphereComp.OnComponentEndOverlap.AddUFunction(this, FName("HandleEndOverlap"));
	}

	// Count a begin overlap and record the name of the other actor.
	UFUNCTION()
	void HandleBeginOverlap(UPrimitiveComponent OverlappedComponent, AActor OtherActor,
		UPrimitiveComponent OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
	{
		BeginOverlapCount++;
		if (OtherActor != nullptr)
		{
			OverlappedActorName = OtherActor.GetName().ToString();
		}
	}

	// Count an end overlap.
	UFUNCTION()
	void HandleEndOverlap(UPrimitiveComponent OverlappedComponent, AActor OtherActor,
		UPrimitiveComponent OtherComp, int32 OtherBodyIndex)
	{
		EndOverlapCount++;
	}

	// Observe that a locally constructed actor holds no counts, no name and no component.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (BeginOverlapCount != 0)
		{
			return false;
		}
		if (EndOverlapCount != 0)
		{
			return false;
		}
		if (OverlappedActorName.Len() != 0)
		{
			return false;
		}
		return SphereComp == nullptr;
	}

	// Observe that writing this actor leaves another actor untouched.
	UFUNCTION()
	bool CopyIndependence(ACoveragePrimitiveCollisionEventsActor Second)
	{
		if (Second == nullptr)
		{
			throw("PrimitiveCollisionEvents setup: required Second is null");
		}
		BeginOverlapCount = 1;
		OverlappedActorName = "Other";

		if (BeginOverlapCount != 1)
		{
			return false;
		}
		if (OverlappedActorName.Len() <= 0)
		{
			return false;
		}
		if (Second.BeginOverlapCount != 0)
		{
			return false;
		}
		return Second.OverlappedActorName.Len() == 0;
	}
}
/** @end */

/**
 * @begin primitive-collision-response
 * @summary Per-channel and all-channel collision responses plus the object type, all read back off a static mesh component. C++ verifies the six flags by path. The observers cover the local-construct default and copy independence.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoveragePrimitiveCollisionResponseActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	UStaticMeshComponent MeshComp;

	UPROPERTY()
	bool ResponseSet = false;

	UPROPERTY()
	bool AllChannelsSet = false;

	UPROPERTY()
	bool ObjectTypeSet = false;

	UPROPERTY()
	bool BlockResponseSet = false;

	UPROPERTY()
	bool OverlapResponseSet = false;

	UPROPERTY()
	bool IgnoreResponseSet = false;

	/*
	 * WorldStory: BeginPlay writes a block, an overlap and an ignore response, then a
	 * blanket all-channel response, then the object type, reading each back.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		// Set response to specific channel
		MeshComp.SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Block);
		BlockResponseSet = MeshComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn) == ECollisionResponse::ECR_Block;

		MeshComp.SetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility, ECollisionResponse::ECR_Overlap);
		OverlapResponseSet = MeshComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility) == ECollisionResponse::ECR_Overlap;

		MeshComp.SetCollisionResponseToChannel(ECollisionChannel::ECC_Camera, ECollisionResponse::ECR_Ignore);
		IgnoreResponseSet = MeshComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_Camera) == ECollisionResponse::ECR_Ignore;
		ResponseSet = BlockResponseSet && OverlapResponseSet && IgnoreResponseSet;

		// Set response to all channels
		MeshComp.SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Block);
		AllChannelsSet =
			MeshComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn) == ECollisionResponse::ECR_Block
			&& MeshComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility) == ECollisionResponse::ECR_Block
			&& MeshComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_Camera) == ECollisionResponse::ECR_Block;

		// Set object type
		MeshComp.SetCollisionObjectType(ECollisionChannel::ECC_WorldDynamic);
		ObjectTypeSet = MeshComp.GetCollisionObjectType() == ECollisionChannel::ECC_WorldDynamic;
	}

	// Observe that a locally constructed actor has no flags and no component.
	UFUNCTION()
	bool DefaultFalse()
	{
		if (ResponseSet)
		{
			return false;
		}
		if (AllChannelsSet)
		{
			return false;
		}
		if (ObjectTypeSet)
		{
			return false;
		}
		if (BlockResponseSet)
		{
			return false;
		}
		if (OverlapResponseSet)
		{
			return false;
		}
		if (IgnoreResponseSet)
		{
			return false;
		}
		return MeshComp == nullptr;
	}

	// Observe that writing this actor leaves another actor untouched.
	UFUNCTION()
	bool CopyIndependence(ACoveragePrimitiveCollisionResponseActor Second)
	{
		if (Second == nullptr)
		{
			throw("PrimitiveCollisionResponse setup: required Second is null");
		}
		ResponseSet = true;
		ObjectTypeSet = true;

		if (!ResponseSet)
		{
			return false;
		}
		if (!ObjectTypeSet)
		{
			return false;
		}
		if (Second.ResponseSet)
		{
			return false;
		}
		return !Second.ObjectTypeSet;
	}
}
/** @end */

/**
 * @begin primitive-hidden-in-game
 * @summary SetHiddenInGame accepted on a static mesh component. C++ verifies the flag and the native bHiddenInGame by path. The observers cover the declared defaults and copy independence.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoveragePrimitiveHiddenInGameActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	UStaticMeshComponent MeshComp;

	UPROPERTY()
	bool InitiallyHidden = true;

	UPROPERTY()
	bool SetHiddenInGameAccepted = false;

	/*
	 * WorldStory: BeginPlay hides the mesh in game and records that the call was
	 * accepted.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		MeshComp.SetHiddenInGame(true);
		SetHiddenInGameAccepted = true;
	}

	// Observe that a locally constructed actor keeps its declared defaults.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (!InitiallyHidden)
		{
			return false;
		}
		if (SetHiddenInGameAccepted)
		{
			return false;
		}
		return MeshComp == nullptr;
	}

	// Observe that writing this actor leaves another actor untouched.
	UFUNCTION()
	bool CopyIndependence(ACoveragePrimitiveHiddenInGameActor Second)
	{
		if (Second == nullptr)
		{
			throw("PrimitiveHiddenInGame setup: required Second is null");
		}
		SetHiddenInGameAccepted = true;
		InitiallyHidden = false;

		if (!SetHiddenInGameAccepted)
		{
			return false;
		}
		if (InitiallyHidden)
		{
			return false;
		}
		if (Second.SetHiddenInGameAccepted)
		{
			return false;
		}
		return Second.InitiallyHidden;
	}
}
/** @end */

/**
 * @begin primitive-hit-events
 * @summary An OnComponentHit binding whose handler records the count and the hit normal. The C++ oracle in this method is HitCount == 0, because no hit is dispatched here. The observers cover the local-construct default and copy.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoveragePrimitiveHitEventsActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	UStaticMeshComponent MeshComp;

	UPROPERTY()
	int HitCount = 0;

	UPROPERTY()
	FVector HitNormal;

	// WorldStory: BeginPlay enables collision and binds the hit delegate.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		MeshComp.SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		MeshComp.SetNotifyRigidBodyCollision(true);

		MeshComp.OnComponentHit.AddUFunction(this, FName("HandleHit"));
	}

	// Count a hit and record the normal it arrived with.
	UFUNCTION()
	void HandleHit(UPrimitiveComponent HitComponent, AActor OtherActor, UPrimitiveComponent OtherComp,
		FVector NormalImpulse, const FHitResult& Hit)
	{
		HitCount++;
		HitNormal = Hit.Normal;
	}

	// Observe that a locally constructed actor has no count, no normal and no component.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (HitCount != 0)
		{
			return false;
		}
		if (HitNormal.X != 0.0f)
		{
			return false;
		}
		if (HitNormal.Y != 0.0f)
		{
			return false;
		}
		if (HitNormal.Z != 0.0f)
		{
			return false;
		}
		return MeshComp == nullptr;
	}

	// Observe that writing this actor leaves another actor untouched.
	UFUNCTION()
	bool CopyIndependence(ACoveragePrimitiveHitEventsActor Second)
	{
		if (Second == nullptr)
		{
			throw("PrimitiveHitEvents setup: required Second is null");
		}
		HitCount = 1;
		HitNormal = FVector(0.0f, 0.0f, 1.0f);

		if (HitCount != 1)
		{
			return false;
		}
		if (HitNormal.Z != 1.0f)
		{
			return false;
		}
		if (Second.HitCount != 0)
		{
			return false;
		}
		return Second.HitNormal.Z == 0.0f;
	}
}
/** @end */

/**
 * @begin primitive-physics
 * @summary Physics simulation, gravity, an impulse and a force applied to a sphere component. C++ verifies the four flags by path. The observers cover the local-construct default and copy independence.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoveragePrimitivePhysicsActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USphereComponent SphereComp;

	UPROPERTY()
	bool PhysicsEnabled = false;

	UPROPERTY()
	bool GravityEnabled = false;

	UPROPERTY()
	bool ImpulseApplied = false;

	UPROPERTY()
	bool ForceApplied = false;

	/*
	 * WorldStory: BeginPlay enables simulation and gravity, then applies an impulse
	 * and a force.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		SphereComp.SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);

		// Enable physics simulation
		SphereComp.SetSimulatePhysics(true);
		PhysicsEnabled = SphereComp.IsSimulatingPhysics();

		// Enable gravity
		SphereComp.SetEnableGravity(true);
		GravityEnabled = SphereComp.IsGravityEnabled();

		// Apply impulse
		SphereComp.AddImpulse(FVector(0.0f, 0.0f, 1000.0f), NAME_None, false);
		ImpulseApplied = true;

		// Apply force
		SphereComp.AddForce(FVector(0.0f, 0.0f, 500.0f), NAME_None, false);
		ForceApplied = true;
	}

	// Observe that a locally constructed actor has no flags and no component.
	UFUNCTION()
	bool DefaultFalse()
	{
		if (PhysicsEnabled)
		{
			return false;
		}
		if (GravityEnabled)
		{
			return false;
		}
		if (ImpulseApplied)
		{
			return false;
		}
		if (ForceApplied)
		{
			return false;
		}
		return SphereComp == nullptr;
	}

	// Observe that writing this actor leaves another actor untouched.
	UFUNCTION()
	bool CopyIndependence(ACoveragePrimitivePhysicsActor Second)
	{
		if (Second == nullptr)
		{
			throw("PrimitivePhysics setup: required Second is null");
		}
		PhysicsEnabled = true;
		ImpulseApplied = true;

		if (!PhysicsEnabled)
		{
			return false;
		}
		if (!ImpulseApplied)
		{
			return false;
		}
		if (Second.PhysicsEnabled)
		{
			return false;
		}
		return !Second.ImpulseApplied;
	}
}
/** @end */

/**
 * @begin primitive-physics-state-readback
 * @summary Simulation, gravity, mass and both velocity components read back off a sphere component. C++ verifies the six flags by path. The observers cover the local-construct default and copy independence.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoveragePrimitivePhysicsStateReadbackActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USphereComponent SphereComp;

	UPROPERTY()
	bool SimulatePhysicsEnabled = false;

	UPROPERTY()
	bool SimulatePhysicsDisabled = false;

	UPROPERTY()
	bool GravityDisabled = false;

	UPROPERTY()
	bool MassOverrideRoundTripped = false;

	UPROPERTY()
	bool LinearVelocityRoundTripped = false;

	UPROPERTY()
	bool AngularVelocityRoundTripped = false;

	/*
	 * WorldStory: BeginPlay walks simulation, gravity, the mass override and both
	 * velocities, reading each back within a tolerance, then switches simulation off.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		SphereComp.SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		SphereComp.SetSimulatePhysics(true);
		SimulatePhysicsEnabled = SphereComp.IsSimulatingPhysics();

		SphereComp.SetEnableGravity(false);
		GravityDisabled = !SphereComp.IsGravityEnabled();

		SphereComp.SetMassOverrideInKg(NAME_None, 125.0f, true);
		float Mass = SphereComp.GetMass();
		MassOverrideRoundTripped = Mass > 124.0f && Mass < 126.0f;

		FVector TargetLinearVelocity = FVector(120.0f, 30.0f, 0.0f);
		SphereComp.SetPhysicsLinearVelocity(TargetLinearVelocity, false, NAME_None);
		FVector LinearVelocity = SphereComp.GetPhysicsLinearVelocity(NAME_None);
		LinearVelocityRoundTripped =
			LinearVelocity.X > 119.0f
			&& LinearVelocity.X < 121.0f
			&& LinearVelocity.Y > 29.0f
			&& LinearVelocity.Y < 31.0f;

		FVector TargetAngularVelocity = FVector(0.0f, 45.0f, 90.0f);
		SphereComp.SetPhysicsAngularVelocityInDegrees(TargetAngularVelocity, false, NAME_None);
		FVector AngularVelocity = SphereComp.GetPhysicsAngularVelocityInDegrees(NAME_None);
		AngularVelocityRoundTripped =
			AngularVelocity.Y > 44.0f
			&& AngularVelocity.Y < 46.0f
			&& AngularVelocity.Z > 89.0f
			&& AngularVelocity.Z < 91.0f;

		SphereComp.SetSimulatePhysics(false);
		SimulatePhysicsDisabled = !SphereComp.IsSimulatingPhysics();
	}

	// Observe that a locally constructed actor has no flags and no component.
	UFUNCTION()
	bool DefaultFalse()
	{
		if (SimulatePhysicsEnabled)
		{
			return false;
		}
		if (SimulatePhysicsDisabled)
		{
			return false;
		}
		if (GravityDisabled)
		{
			return false;
		}
		if (MassOverrideRoundTripped)
		{
			return false;
		}
		if (LinearVelocityRoundTripped)
		{
			return false;
		}
		if (AngularVelocityRoundTripped)
		{
			return false;
		}
		return SphereComp == nullptr;
	}

	// Observe that writing this actor leaves another actor untouched.
	UFUNCTION()
	bool CopyIndependence(ACoveragePrimitivePhysicsStateReadbackActor Second)
	{
		if (Second == nullptr)
		{
			throw("PrimitivePhysicsStateReadback setup: required Second is null");
		}
		SimulatePhysicsEnabled = true;
		MassOverrideRoundTripped = true;

		if (!SimulatePhysicsEnabled)
		{
			return false;
		}
		if (!MassOverrideRoundTripped)
		{
			return false;
		}
		if (Second.SimulatePhysicsEnabled)
		{
			return false;
		}
		return !Second.MassOverrideRoundTripped;
	}
}
/** @end */

/**
 * @begin primitive-rendering
 * @summary Visibility, shadow casting and the custom depth setters on a static mesh component. C++ verifies the flags by path. The observers cover the local-construct default and copy independence.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoveragePrimitiveRenderingActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	UStaticMeshComponent MeshComp;

	UPROPERTY()
	bool InitiallyVisible = false;

	UPROPERTY()
	bool AfterSetVisible = false;

	UPROPERTY()
	bool InitiallyCastsShadow = false;

	UPROPERTY()
	bool AfterSetCastShadow = false;

	UPROPERTY()
	bool CustomDepthCallAccepted = false;

	/*
	 * WorldStory: BeginPlay reads the starting visibility, hides the mesh, disables
	 * its shadow, then turns on custom depth with a stencil value.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		InitiallyVisible = MeshComp.IsVisible();

		MeshComp.SetVisibility(false);
		AfterSetVisible = MeshComp.IsVisible();

		MeshComp.SetCastShadow(false);
		AfterSetCastShadow = true;

		MeshComp.SetRenderCustomDepth(true);
		MeshComp.SetCustomDepthStencilValue(128);
		CustomDepthCallAccepted = true;
	}

	// Observe that a locally constructed actor has no flags and no component.
	UFUNCTION()
	bool DefaultFalse()
	{
		if (InitiallyVisible)
		{
			return false;
		}
		if (AfterSetVisible)
		{
			return false;
		}
		if (InitiallyCastsShadow)
		{
			return false;
		}
		if (AfterSetCastShadow)
		{
			return false;
		}
		if (CustomDepthCallAccepted)
		{
			return false;
		}
		return MeshComp == nullptr;
	}

	// Observe that writing this actor leaves another actor untouched.
	UFUNCTION()
	bool CopyIndependence(ACoveragePrimitiveRenderingActor Second)
	{
		if (Second == nullptr)
		{
			throw("PrimitiveRendering setup: required Second is null");
		}
		CustomDepthCallAccepted = true;
		AfterSetCastShadow = true;

		if (!CustomDepthCallAccepted)
		{
			return false;
		}
		if (!AfterSetCastShadow)
		{
			return false;
		}
		if (Second.CustomDepthCallAccepted)
		{
			return false;
		}
		return !Second.AfterSetCastShadow;
	}
}
/** @end */

/**
 * @begin primitive-trace-object-query-readback
 * @summary FCollisionObjectQueryParams and FCollisionResponseContainer round-tripped, plus the trace channel enums read. C++ verifies the four flags by path. The observers cover the local-construct default and copy independence.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoveragePrimitiveTraceObjectQueryActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USphereComponent SphereComp;

	UPROPERTY()
	bool TraceChannelsReadable = false;

	UPROPERTY()
	bool ObjectQueryChannelsValidated = false;

	UPROPERTY()
	bool ObjectQueryParamsRoundTripped = false;

	UPROPERTY()
	bool ResponseContainerRoundTripped = false;

	/*
	 * WorldStory: BeginPlay reads both trace channels, validates which channels are
	 * legal object queries, round-trips an object query bitfield and a response
	 * container, then resets the sphere's own collision state.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		TraceChannelsReadable =
			int(ECollisionChannel::ECC_Visibility) >= 0
			&& int(ECollisionChannel::ECC_Camera) >= 0;

		ObjectQueryChannelsValidated =
			FCollisionObjectQueryParams::IsValidObjectQuery(ECollisionChannel::ECC_WorldStatic)
			&& FCollisionObjectQueryParams::IsValidObjectQuery(ECollisionChannel::ECC_WorldDynamic)
			&& FCollisionObjectQueryParams::IsValidObjectQuery(ECollisionChannel::ECC_Pawn)
			&& FCollisionObjectQueryParams::IsValidObjectQuery(ECollisionChannel::ECC_PhysicsBody)
			&& !FCollisionObjectQueryParams::IsValidObjectQuery(ECollisionChannel::ECC_Visibility)
			&& !FCollisionObjectQueryParams::IsValidObjectQuery(ECollisionChannel::ECC_Camera);

		FCollisionObjectQueryParams ObjectParams;
		ObjectParams.AddObjectTypesToQuery(ECollisionChannel::ECC_WorldStatic);
		ObjectParams.AddObjectTypesToQuery(ECollisionChannel::ECC_WorldDynamic);
		ObjectParams.AddObjectTypesToQuery(ECollisionChannel::ECC_Pawn);
		int64 BeforeRemove = ObjectParams.GetQueryBitfield64();
		ObjectParams.RemoveObjectTypesToQuery(ECollisionChannel::ECC_Pawn);
		int64 AfterRemove = ObjectParams.GetQueryBitfield64();
		ObjectQueryParamsRoundTripped =
			ObjectParams.IsValid()
			&& BeforeRemove != 0
			&& AfterRemove != 0
			&& BeforeRemove != AfterRemove
			&& ObjectParams.GetObjectTypesToQuery() == AfterRemove;

		FCollisionResponseContainer Responses(ECollisionResponse::ECR_Ignore);
		bool bSetVisibility = Responses.SetResponse(ECollisionChannel::ECC_Visibility, ECollisionResponse::ECR_Block);
		bool bSetPawn = Responses.SetResponse(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Overlap);
		bool bSetAll = Responses.SetAllChannels(ECollisionResponse::ECR_Block);
		ResponseContainerRoundTripped =
			bSetVisibility
			&& bSetPawn
			&& bSetAll
			&& Responses.GetResponse(ECollisionChannel::ECC_Visibility) == ECollisionResponse::ECR_Block
			&& Responses.GetResponse(ECollisionChannel::ECC_Pawn) == ECollisionResponse::ECR_Block
			&& Responses.GetResponse(ECollisionChannel::ECC_Camera) == ECollisionResponse::ECR_Block;

		SphereComp.SetCollisionObjectType(ECollisionChannel::ECC_WorldDynamic);
		SphereComp.SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
	}

	// Observe that a locally constructed actor has no flags and no component.
	UFUNCTION()
	bool DefaultFalse()
	{
		if (TraceChannelsReadable)
		{
			return false;
		}
		if (ObjectQueryChannelsValidated)
		{
			return false;
		}
		if (ObjectQueryParamsRoundTripped)
		{
			return false;
		}
		if (ResponseContainerRoundTripped)
		{
			return false;
		}
		return SphereComp == nullptr;
	}

	// Observe that writing this actor leaves another actor untouched.
	UFUNCTION()
	bool CopyIndependence(ACoveragePrimitiveTraceObjectQueryActor Second)
	{
		if (Second == nullptr)
		{
			throw("PrimitiveTraceObjectQueryReadback setup: required Second is null");
		}
		TraceChannelsReadable = true;

		if (!TraceChannelsReadable)
		{
			return false;
		}
		return !Second.TraceChannelsReadable;
	}
}
/** @end */

/**
 * @begin receive-end-play
 * @summary A component whose EndPlay sets bCleanedUp. C++ begins play, destroys the host and ticks the world, then verifies bCleanedUp through its path. The observers cover the local-construct default and copy independence.
 * @topic Deferred
 */
UCLASS()
class UTestComponentReceiveEndPlay : UActorComponent
{
	UPROPERTY()
	bool bCleanedUp = false;

	// WorldStory: EndPlay flips bCleanedUp to true.
	UFUNCTION(BlueprintOverride)
	void EndPlay(EEndPlayReason Reason)
	{
		bCleanedUp = true;
	}

	// Observe that a locally constructed component has not cleaned up.
	UFUNCTION()
	bool DefaultFalse()
	{
		return bCleanedUp == false;
	}

	// Observe that writing this component leaves another component untouched.
	UFUNCTION()
	bool CopyIndependence(UTestComponentReceiveEndPlay Second)
	{
		if (Second == nullptr)
		{
			throw("ReceiveEndPlay setup: required Second is null");
		}
		bCleanedUp = true;

		if (!bCleanedUp)
		{
			return false;
		}
		return Second.bCleanedUp == false;
	}
}
/** @end */

/**
 * @begin return-components-to-cpp
 * @summary Typed components and component arrays returned to C++. The entrypoint names are part of the C++ contract and are kept verbatim. The observers cover the local-construct default and the empty-name lookup vector.
 */
UCLASS()
class UReturnComponentBase : USceneComponent
{
}

// The derived component whose identity C++ checks separately from the base.
UCLASS()
class UReturnComponentDerived : UReturnComponentBase
{
}

UCLASS()
class ATestActorReturnComponentsToCpp : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent RootScene;

	UPROPERTY(DefaultComponent, Attach = RootScene)
	UReturnComponentBase BaseA;

	UPROPERTY(DefaultComponent, Attach = RootScene)
	UReturnComponentBase BaseB;

	UPROPERTY(DefaultComponent, Attach = RootScene)
	UReturnComponentDerived DerivedA;

	UPROPERTY(DefaultComponent, Attach = RootScene)
	UReturnComponentDerived DerivedB;

	UPROPERTY(DefaultComponent, Attach = RootScene)
	UBillboardComponent BillboardA;

	UPROPERTY(DefaultComponent, Attach = RootScene)
	UBillboardComponent BillboardB;

	UPROPERTY()
	TArray<UActorComponent> StoredBaseFamily;

	UPROPERTY()
	TArray<UActorComponent> StoredAllComponents;

	UPROPERTY()
	TArray<UActorComponent> StoredBillboards;

	// Return the first base component to C++.
	UFUNCTION()
	UActorComponent ReturnBaseAForCpp()
	{
		return BaseA;
	}

	// Return the second derived component to C++.
	UFUNCTION()
	UActorComponent ReturnDerivedBForCpp()
	{
		return DerivedB;
	}

	// Resolve a component by name for C++.
	UFUNCTION()
	UActorComponent ReturnComponentByNameForCpp(FName ComponentName)
	{
		return GetComponent(UActorComponent::StaticClass(), ComponentName);
	}

	// Create and return an explicitly named scene component for C++.
	UFUNCTION()
	USceneComponent ReturnCreatedNamedSceneForCpp()
	{
		return Cast<USceneComponent>(CreateComponent(USceneComponent::StaticClass(), FName("CppExplicitNamedScene")));
	}

	// Fill an array with the base component family for C++.
	UFUNCTION()
	void ReturnBaseFamilyArrayForCpp(TArray<UActorComponent>& OutComponents)
	{
		GetAllComponents(UReturnComponentBase::StaticClass(), OutComponents);
	}

	// Fill an array with every component for C++.
	UFUNCTION()
	void ReturnAllComponentsArrayForCpp(TArray<UActorComponent>& OutComponents)
	{
		GetAllComponents(UActorComponent::StaticClass(), OutComponents);
	}

	// Append the billboard components onto an array for C++.
	UFUNCTION()
	void AppendBillboardArrayForCpp(TArray<UActorComponent>& OutComponents)
	{
		GetAllComponents(UBillboardComponent::StaticClass(), OutComponents);
	}

	// Store three query results on the actor so C++ can inspect them afterwards.
	UFUNCTION()
	void StoreComponentArraysForCpp()
	{
		StoredBaseFamily.Empty();
		GetAllComponents(UReturnComponentBase::StaticClass(), StoredBaseFamily);

		StoredAllComponents.Empty();
		GetAllComponents(UActorComponent::StaticClass(), StoredAllComponents);

		StoredBillboards.Empty();
		GetAllComponents(UBillboardComponent::StaticClass(), StoredBillboards);
	}

	// Observe that a locally constructed actor has stored nothing and holds no components.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (StoredBaseFamily.Num() != 0)
		{
			return false;
		}
		if (StoredAllComponents.Num() != 0)
		{
			return false;
		}
		if (StoredBillboards.Num() != 0)
		{
			return false;
		}
		if (BaseA != nullptr)
		{
			return false;
		}
		if (DerivedB != nullptr)
		{
			return false;
		}
		if (ReturnBaseAForCpp() != nullptr)
		{
			return false;
		}
		if (ReturnDerivedBForCpp() != nullptr)
		{
			return false;
		}
		return ReturnComponentByNameForCpp(FName("Missing")) == nullptr;
	}

	// Observe that looking up an empty name does not resolve.
	UFUNCTION()
	bool MissingNameNull()
	{
		return ReturnComponentByNameForCpp(FName("")) == nullptr;
	}
}
/** @end */

/**
 * @begin scene-component-complete-transform
 * @summary A complete world transform set on a scene component and read back through GetComponentTransform. C++ verifies the final location, rotation and scale. The observers cover the local-construct default and copy independence.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageSceneComponentCompleteTransformActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY()
	FVector FinalLocation;

	UPROPERTY()
	FRotator FinalRotation;

	UPROPERTY()
	FVector FinalScale;

	/*
	 * WorldStory: BeginPlay builds a complete transform, applies it without sweeping,
	 * then reads it back and stores the three parts.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		// Create and set a complete transform
		FTransform NewTransform;
		NewTransform.SetLocation(FVector(100.0f, 200.0f, 300.0f));
		NewTransform.SetRotation(FQuat(FRotator(10.0f, 20.0f, 30.0f)));
		NewTransform.SetScale3D(FVector(1.5f, 1.5f, 1.5f));

		// SetWorldTransform is a reflective K2_ bind requiring the sweep/teleport
		// arguments (FHitResult& has no AS default).
		FHitResult SweepHit;
		Root.SetWorldTransform(NewTransform, false, SweepHit, false);

		// Read back using GetComponentTransform
		FTransform CurrentTransform = Root.GetComponentTransform();
		FinalLocation = CurrentTransform.GetLocation();
		FinalRotation = CurrentTransform.GetRotation().Rotator();
		FinalScale = CurrentTransform.GetScale3D();
	}

	// Observe that a locally constructed actor holds no transform and no component.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (FinalLocation.X != 0.0f)
		{
			return false;
		}
		if (FinalRotation.Pitch != 0.0f)
		{
			return false;
		}
		if (FinalScale.X != 0.0f)
		{
			return false;
		}
		return Root == nullptr;
	}

	// Observe that writing this actor leaves another actor untouched.
	UFUNCTION()
	bool CopyIndependence(ACoverageSceneComponentCompleteTransformActor Second)
	{
		if (Second == nullptr)
		{
			throw("SceneComponentCompleteTransform setup: required Second is null");
		}
		FinalLocation = FVector(100.0f, 200.0f, 300.0f);
		FinalScale = FVector(1.5f, 1.5f, 1.5f);

		if (FinalLocation.X != 100.0f)
		{
			return false;
		}
		if (FinalScale.X != 1.5f)
		{
			return false;
		}
		if (Second.FinalLocation.X != 0.0f)
		{
			return false;
		}
		return Second.FinalScale.X == 0.0f;
	}
}
/** @end */
