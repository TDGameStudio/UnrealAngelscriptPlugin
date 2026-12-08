/**
 * @version v1
 * @summary Component fixture suite part 5 split from Component.as.
 * @topic Unreal
 * @topic World
 */
/**
 * @begin primitive-collision-events
 * @summary OnComponentBeginOverlap and OnComponentEndOverlap bound on a sphere component. C++ spawns an overlapping actor and verifies the counts and the recorded name by path. The observers cover the local-construct default and.
 * @topic Component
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

	/**
	 * WorldStory: BeginPlay configures the sphere for overlaps and binds both
	 * overlap delegates.
	 *
	 * @Kind WorldStory
	 * @Covers Component.PrimitiveCollisionEvents
	 * @Inputs a default-attached USphereComponent
	 * @Return both delegates bound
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

	/**
	 * Count a begin overlap and record the name of the other actor.
	 *
	 * @Kind EventHandler
	 * @Covers Component.PrimitiveCollisionEvents
	 * @Inputs both components, the other actor, the body index, the sweep flag and the sweep result
	 * @Return BeginOverlapCount incremented and OverlappedActorName set from the other actor
	 * @Param OverlappedComponent the component that was overlapped
	 * @Param OtherActor the other actor in the overlap
	 * @Param OtherComp the other component in the overlap
	 * @Param OtherBodyIndex the body index of the other component
	 * @Param bFromSweep whether the overlap came from a sweep
	 * @Param SweepResult the sweep result
	 */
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

	/**
	 * Count an end overlap.
	 *
	 * @Kind EventHandler
	 * @Covers Component.PrimitiveCollisionEvents
	 * @Inputs both components, the other actor and the body index
	 * @Return EndOverlapCount incremented
	 * @Param OverlappedComponent the component that was overlapped
	 * @Param OtherActor the other actor in the overlap
	 * @Param OtherComp the other component in the overlap
	 * @Param OtherBodyIndex the body index of the other component
	 */
	UFUNCTION()
	void HandleEndOverlap(UPrimitiveComponent OverlappedComponent, AActor OtherActor,
		UPrimitiveComponent OtherComp, int32 OtherBodyIndex)
	{
		EndOverlapCount++;
	}

	/**
	 * Observe that a locally constructed actor holds no counts, no name and no component.
	 *
	 * @Kind Observe
	 * @Covers Component.PrimitiveCollisionEvents
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when both counts are 0, the name is empty and SphereComp is null
	 * @Boundary null default component
	 */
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

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.PrimitiveCollisionEvents
	 * @Inputs this actor plus a second actor
	 * @Return true when this holds the overlapped state and the other stays empty
	 * @Param Second the other actor, expected to stay at its defaults
	 * @Boundary copy independence
	 */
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
 * @topic Component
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

	/**
	 * WorldStory: BeginPlay writes a block, an overlap and an ignore response, then a
	 * blanket all-channel response, then the object type, reading each back.
	 *
	 * @Kind WorldStory
	 * @Covers Component.PrimitiveCollisionResponse
	 * @Inputs a default-attached UStaticMeshComponent
	 * @Return all six flags true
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

	/**
	 * Observe that a locally constructed actor has no flags and no component.
	 *
	 * @Kind Observe
	 * @Covers Component.PrimitiveCollisionResponse
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when all six flags are clear and MeshComp is null
	 * @Boundary null default component
	 */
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

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.PrimitiveCollisionResponse
	 * @Inputs this actor plus a second actor
	 * @Return true when this holds both flags and the other stays clear
	 * @Param Second the other actor, expected to stay at its defaults
	 * @Boundary copy independence
	 */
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
 * @topic Component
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

	/**
	 * WorldStory: BeginPlay hides the mesh in game and records that the call was
	 * accepted.
	 *
	 * @Kind WorldStory
	 * @Covers Component.PrimitiveHiddenInGame
	 * @Inputs a default-attached UStaticMeshComponent
	 * @Return SetHiddenInGameAccepted true
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		MeshComp.SetHiddenInGame(true);
		SetHiddenInGameAccepted = true;
	}

	/**
	 * Observe that a locally constructed actor keeps its declared defaults.
	 *
	 * @Kind Observe
	 * @Covers Component.PrimitiveHiddenInGame
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when InitiallyHidden is true, the flag is clear and MeshComp is null
	 * @Boundary declared defaults
	 */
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

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.PrimitiveHiddenInGame
	 * @Inputs this actor plus a second actor
	 * @Return true when this is flipped and the other keeps its declared defaults
	 * @Param Second the other actor, expected to stay at its defaults
	 * @Boundary copy independence
	 */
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
 * @topic Component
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

	/**
	 * WorldStory: BeginPlay enables collision and binds the hit delegate.
	 *
	 * @Kind WorldStory
	 * @Covers Component.PrimitiveHitEvents
	 * @Inputs a default-attached UStaticMeshComponent
	 * @Return the hit delegate bound; HitCount stays 0 because nothing is dispatched here
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		MeshComp.SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		MeshComp.SetNotifyRigidBodyCollision(true);

		MeshComp.OnComponentHit.AddUFunction(this, FName("HandleHit"));
	}

	/**
	 * Count a hit and record the normal it arrived with.
	 *
	 * @Kind EventHandler
	 * @Covers Component.PrimitiveHitEvents
	 * @Inputs both components, the other actor, the impulse and the hit result
	 * @Return HitCount incremented and HitNormal set from the hit result
	 * @Param HitComponent the component that was hit
	 * @Param OtherActor the other actor in the hit
	 * @Param OtherComp the other component in the hit
	 * @Param NormalImpulse the impulse delivered by the hit
	 * @Param Hit the hit result
	 */
	UFUNCTION()
	void HandleHit(UPrimitiveComponent HitComponent, AActor OtherActor, UPrimitiveComponent OtherComp,
		FVector NormalImpulse, const FHitResult& Hit)
	{
		HitCount++;
		HitNormal = Hit.Normal;
	}

	/**
	 * Observe that a locally constructed actor has no count, no normal and no component.
	 *
	 * @Kind Observe
	 * @Covers Component.PrimitiveHitEvents
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when the count is 0, the normal is zero and MeshComp is null
	 * @Boundary null default component
	 */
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

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.PrimitiveHitEvents
	 * @Inputs this actor plus a second actor
	 * @Return true when this holds the recorded hit and the other stays at zero
	 * @Param Second the other actor, expected to stay at zero
	 * @Boundary copy independence
	 */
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
 * @topic Component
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

	/**
	 * WorldStory: BeginPlay enables simulation and gravity, then applies an impulse
	 * and a force.
	 *
	 * @Kind WorldStory
	 * @Covers Component.PrimitivePhysics
	 * @Inputs a default-attached USphereComponent
	 * @Return all four flags true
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

	/**
	 * Observe that a locally constructed actor has no flags and no component.
	 *
	 * @Kind Observe
	 * @Covers Component.PrimitivePhysics
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when all four flags are clear and SphereComp is null
	 * @Boundary null default component
	 */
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

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.PrimitivePhysics
	 * @Inputs this actor plus a second actor
	 * @Return true when this holds both flags and the other stays clear
	 * @Param Second the other actor, expected to stay at its defaults
	 * @Boundary copy independence
	 */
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
 * @topic Component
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

	/**
	 * WorldStory: BeginPlay walks simulation, gravity, the mass override and both
	 * velocities, reading each back within a tolerance, then switches simulation off.
	 *
	 * @Kind WorldStory
	 * @Covers Component.PrimitivePhysicsStateReadback
	 * @Inputs a default-attached USphereComponent
	 * @Return all six flags true; mass 125, linear (120, 30, 0), angular (0, 45, 90)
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

	/**
	 * Observe that a locally constructed actor has no flags and no component.
	 *
	 * @Kind Observe
	 * @Covers Component.PrimitivePhysicsStateReadback
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when all six flags are clear and SphereComp is null
	 * @Boundary null default component
	 */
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

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.PrimitivePhysicsStateReadback
	 * @Inputs this actor plus a second actor
	 * @Return true when this holds both flags and the other stays clear
	 * @Param Second the other actor, expected to stay at its defaults
	 * @Boundary copy independence
	 */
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
 * @topic Component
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

	/**
	 * WorldStory: BeginPlay reads the starting visibility, hides the mesh, disables
	 * its shadow, then turns on custom depth with a stencil value.
	 *
	 * @Kind WorldStory
	 * @Covers Component.PrimitiveRendering
	 * @Inputs a default-attached UStaticMeshComponent
	 * @Return InitiallyVisible true, AfterSetVisible false, AfterSetCastShadow true, CustomDepthCallAccepted true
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

	/**
	 * Observe that a locally constructed actor has no flags and no component.
	 *
	 * @Kind Observe
	 * @Covers Component.PrimitiveRendering
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when all five flags are clear and MeshComp is null
	 * @Boundary null default component
	 */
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

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.PrimitiveRendering
	 * @Inputs this actor plus a second actor
	 * @Return true when this holds both flags and the other stays clear
	 * @Param Second the other actor, expected to stay at its defaults
	 * @Boundary copy independence
	 */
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
 * @topic Component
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

	/**
	 * WorldStory: BeginPlay reads both trace channels, validates which channels are
	 * legal object queries, round-trips an object query bitfield and a response
	 * container, then resets the sphere's own collision state.
	 *
	 * @Kind WorldStory
	 * @Covers Component.PrimitiveTraceObjectQueryReadback
	 * @Inputs a default-attached USphereComponent
	 * @Return all four flags true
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

	/**
	 * Observe that a locally constructed actor has no flags and no component.
	 *
	 * @Kind Observe
	 * @Covers Component.PrimitiveTraceObjectQueryReadback
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when all four flags are clear and SphereComp is null
	 * @Boundary null default component
	 */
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

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.PrimitiveTraceObjectQueryReadback
	 * @Inputs this actor plus a second actor
	 * @Return true when this is flagged and the other is not
	 * @Param Second the other actor, expected to stay unflagged
	 * @Boundary copy independence
	 */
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
 * @topic Component
 */
UCLASS()
class UTestComponentReceiveEndPlay : UActorComponent
{
	UPROPERTY()
	bool bCleanedUp = false;

	/**
	 * WorldStory: EndPlay flips bCleanedUp to true.
	 *
	 * @Kind WorldStory
	 * @Covers Component.ReceiveEndPlay
	 * @Inputs the end play reason supplied by the engine
	 * @Return bCleanedUp == true once EndPlay has run
	 * @Param Reason why the component is ending play
	 */
	UFUNCTION(BlueprintOverride)
	void EndPlay(EEndPlayReason Reason)
	{
		bCleanedUp = true;
	}

	/**
	 * Observe that a locally constructed component has not cleaned up.
	 *
	 * @Kind Observe
	 * @Covers Component.ReceiveEndPlay
	 * @Inputs a component that has not ended play
	 * @Return true when bCleanedUp is false
	 * @Boundary local construct
	 */
	UFUNCTION()
	bool DefaultFalse()
	{
		return bCleanedUp == false;
	}

	/**
	 * Observe that writing this component leaves another component untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.ReceiveEndPlay
	 * @Inputs this component plus a second component
	 * @Return true when this is cleaned up and the other is not
	 * @Param Second the other component, expected to stay unflagged
	 * @Boundary copy independence
	 */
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
 * @topic Component
 */
UCLASS()
class UReturnComponentBase : USceneComponent
{
}

/**
 * The derived component whose identity C++ checks separately from the base.
 *
 * @Covers Component.ReturnComponentsToCpp
 * @Inputs none
 * @Return a component derived from UReturnComponentBase
 */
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

	/**
	 * Return the first base component to C++.
	 *
	 * @Kind Observe
	 * @Covers Component.ReturnComponentsToCpp
	 * @Inputs none
	 * @Return BaseA, or null before the actor is spawned
	 */
	UFUNCTION()
	UActorComponent ReturnBaseAForCpp()
	{
		return BaseA;
	}

	/**
	 * Return the second derived component to C++.
	 *
	 * @Kind Observe
	 * @Covers Component.ReturnComponentsToCpp
	 * @Inputs none
	 * @Return DerivedB, or null before the actor is spawned
	 */
	UFUNCTION()
	UActorComponent ReturnDerivedBForCpp()
	{
		return DerivedB;
	}

	/**
	 * Resolve a component by name for C++.
	 *
	 * @Kind Observe
	 * @Covers Component.ReturnComponentsToCpp
	 * @Inputs a component name to look up
	 * @Return the named component, or null when the name does not resolve
	 * @Param ComponentName the name to look up
	 */
	UFUNCTION()
	UActorComponent ReturnComponentByNameForCpp(FName ComponentName)
	{
		return GetComponent(UActorComponent::StaticClass(), ComponentName);
	}

	/**
	 * Create and return an explicitly named scene component for C++.
	 *
	 * @Kind Action
	 * @Covers Component.ReturnComponentsToCpp
	 * @Inputs none
	 * @Return the new scene component named CppExplicitNamedScene
	 */
	UFUNCTION()
	USceneComponent ReturnCreatedNamedSceneForCpp()
	{
		return Cast<USceneComponent>(CreateComponent(USceneComponent::StaticClass(), FName("CppExplicitNamedScene")));
	}

	/**
	 * Fill an array with the base component family for C++.
	 *
	 * @Kind Observe
	 * @Covers Component.ReturnComponentsToCpp
	 * @Inputs an array to fill
	 * @Return every UReturnComponentBase in the actor
	 * @Param OutComponents the array to fill
	 */
	UFUNCTION()
	void ReturnBaseFamilyArrayForCpp(TArray<UActorComponent>& OutComponents)
	{
		GetAllComponents(UReturnComponentBase::StaticClass(), OutComponents);
	}

	/**
	 * Fill an array with every component for C++.
	 *
	 * @Kind Observe
	 * @Covers Component.ReturnComponentsToCpp
	 * @Inputs an array to fill
	 * @Return every UActorComponent in the actor
	 * @Param OutComponents the array to fill
	 */
	UFUNCTION()
	void ReturnAllComponentsArrayForCpp(TArray<UActorComponent>& OutComponents)
	{
		GetAllComponents(UActorComponent::StaticClass(), OutComponents);
	}

	/**
	 * Append the billboard components onto an array for C++.
	 *
	 * @Kind Observe
	 * @Covers Component.ReturnComponentsToCpp
	 * @Inputs an array to append onto
	 * @Return the billboards appended to whatever the array already held
	 * @Param OutComponents the array to append onto
	 */
	UFUNCTION()
	void AppendBillboardArrayForCpp(TArray<UActorComponent>& OutComponents)
	{
		GetAllComponents(UBillboardComponent::StaticClass(), OutComponents);
	}

	/**
	 * Store three query results on the actor so C++ can inspect them afterwards.
	 *
	 * @Kind Action
	 * @Covers Component.ReturnComponentsToCpp
	 * @Inputs none
	 * @Return StoredBaseFamily, StoredAllComponents and StoredBillboards refilled
	 */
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

	/**
	 * Observe that a locally constructed actor has stored nothing and holds no components.
	 *
	 * @Kind Observe
	 * @Covers Component.ReturnComponentsToCpp
	 * @Inputs an actor that has not been spawned
	 * @Return true when all three arrays are empty and all four lookups return null
	 * @Boundary null default components
	 */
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

	/**
	 * Observe that looking up an empty name does not resolve.
	 *
	 * @Kind Observe
	 * @Covers Component.ReturnComponentsToCpp
	 * @Inputs an unset component name
	 * @Return true when the lookup returns null
	 * @Boundary empty name
	 */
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
 * @topic Component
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

	/**
	 * WorldStory: BeginPlay builds a complete transform, applies it without sweeping,
	 * then reads it back and stores the three parts.
	 *
	 * @Kind WorldStory
	 * @Covers Component.SceneComponentCompleteTransform
	 * @Inputs a default-attached USceneComponent
	 * @Return FinalLocation (100, 200, 300), FinalRotation ~(10, 20, 30), FinalScale (1.5, 1.5, 1.5)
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

	/**
	 * Observe that a locally constructed actor holds no transform and no component.
	 *
	 * @Kind Observe
	 * @Covers Component.SceneComponentCompleteTransform
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when location, rotation and scale are zero and Root is null
	 * @Boundary null default component
	 */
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

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.SceneComponentCompleteTransform
	 * @Inputs this actor plus a second actor
	 * @Return true when this holds the transform and the other stays at zero
	 * @Param Second the other actor, expected to stay at zero
	 * @Boundary copy independence
	 */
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
