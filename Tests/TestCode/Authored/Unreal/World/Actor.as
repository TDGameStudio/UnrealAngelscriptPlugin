/**
 * @summary World actor spawn, query, and lifecycle stories.
 * @topic Unreal, World, GameTest
 */

/**
 * @begin factories-and-transform-mutators
 * @summary FRotator and FQuat factories plus the FTransform Blend, BlendWith and SetRotation mutators. C++ runs ExecuteAndExtractStruct against each Get* entrypoint and compares the result with the native equivalent, so those names.
 */
namespace ActorTest
{
	// Build a rotator from three orthonormal axes.
	UFUNCTION()
	FRotator GetAxesRotator()
	{
		return FRotator::MakeFromAxes(FVector(1.0f, 0.0f, 0.0f), FVector(0.0f, 1.0f, 0.0f), FVector(0.0f, 0.0f, 1.0f));
	}

	// Read the forward vector straight off the factory result.
	UFUNCTION()
	FVector GetAxesForward()
	{
		return GetAxesRotator().GetForwardVector();
	}

	// Read the forward vector through a named rotator instead of the temporary.
	UFUNCTION()
	FVector GetAxesForwardMember()
	{
		const FRotator Rotator = GetAxesRotator();
		return Rotator.GetForwardVector();
	}

	// Read the right vector straight off the factory result.
	UFUNCTION()
	FVector GetAxesRight()
	{
		return GetAxesRotator().GetRightVector();
	}

	// Read the right vector through a named rotator instead of the temporary.
	UFUNCTION()
	FVector GetAxesRightMember()
	{
		const FRotator Rotator = GetAxesRotator();
		return Rotator.GetRightVector();
	}

	// Read the up vector straight off the factory result.
	UFUNCTION()
	FVector GetAxesUp()
	{
		return GetAxesRotator().GetUpVector();
	}

	// Read the up vector through a named rotator instead of the temporary.
	UFUNCTION()
	FVector GetAxesUpMember()
	{
		const FRotator Rotator = GetAxesRotator();
		return Rotator.GetUpVector();
	}

	// Compose two rotators.
	UFUNCTION()
	FRotator GetComposedRotator()
	{
		const FRotator A = FRotator(0.0f, 90.0f, 0.0f);
		const FRotator B = FRotator(45.0f, 0.0f, 0.0f);
		return A.Compose(B);
	}

	// Measure the angular distance between two rotators.
	UFUNCTION()
	double GetRotatorAngularDistance()
	{
		const FRotator A = FRotator(0.0f, 0.0f, 0.0f);
		const FRotator B = FRotator(0.0f, 90.0f, 0.0f);
		return A.AngularDistance(B);
	}

	// Build a quaternion with X as the forward axis.
	UFUNCTION()
	FQuat GetQuatFromX()
	{
		return FQuat::MakeFromX(FVector(1.0f, 1.0f, 0.0f));
	}

	// Build a quaternion with Y as the forward axis.
	UFUNCTION()
	FQuat GetQuatFromY()
	{
		return FQuat::MakeFromY(FVector(-1.0f, 1.0f, 0.0f));
	}

	// Build a quaternion with Z as the forward axis.
	UFUNCTION()
	FQuat GetQuatFromZ()
	{
		return FQuat::MakeFromZ(FVector(0.0f, 0.0f, 1.0f));
	}

	// Build a quaternion from an X forward and a Y right axis.
	UFUNCTION()
	FQuat GetQuatFromXY()
	{
		return FQuat::MakeFromXY(FVector(1.0f, 1.0f, 0.0f), FVector(-1.0f, 1.0f, 0.0f));
	}

	// Build a quaternion from an X forward and a Z up axis.
	UFUNCTION()
	FQuat GetQuatFromXZ()
	{
		return FQuat::MakeFromXZ(FVector(1.0f, 1.0f, 0.0f), FVector(0.0f, 0.0f, 1.0f));
	}

	// Build a quaternion from a Y forward and an X right axis.
	UFUNCTION()
	FQuat GetQuatFromYX()
	{
		return FQuat::MakeFromYX(FVector(-1.0f, 1.0f, 0.0f), FVector(1.0f, 1.0f, 0.0f));
	}

	// Build a quaternion from a Y forward and a Z up axis.
	UFUNCTION()
	FQuat GetQuatFromYZ()
	{
		return FQuat::MakeFromYZ(FVector(-1.0f, 1.0f, 0.0f), FVector(0.0f, 0.0f, 1.0f));
	}

	// Build a quaternion from a Z forward and an X right axis.
	UFUNCTION()
	FQuat GetQuatFromZX()
	{
		return FQuat::MakeFromZX(FVector(0.0f, 0.0f, 1.0f), FVector(1.0f, 1.0f, 0.0f));
	}

	// Build a quaternion from a Z forward and a Y right axis.
	UFUNCTION()
	FQuat GetQuatFromZY()
	{
		return FQuat::MakeFromZY(FVector(0.0f, 0.0f, 1.0f), FVector(-1.0f, 1.0f, 0.0f));
	}

	// Blend two transforms into a fresh result.
	UFUNCTION()
	FTransform GetBlendTransform()
	{
		FTransform Result;
		const FTransform A = FTransform(FRotator(10.0f, 20.0f, 30.0f), FVector(100.0f, -50.0f, 25.0f), FVector(1.25f, 0.75f, 2.0f));
		const FTransform B = FTransform(FRotator(-20.0f, 70.0f, 10.0f), FVector(-40.0f, 80.0f, 5.0f), FVector(0.5f, 1.5f, 1.0f));
		Result.Blend(A, B, 0.25f);
		return Result;
	}

	// Blend another transform into an existing one in place.
	UFUNCTION()
	FTransform GetBlendWithTransform()
	{
		FTransform Result = FTransform(FRotator(10.0f, 20.0f, 30.0f), FVector(100.0f, -50.0f, 25.0f), FVector(1.25f, 0.75f, 2.0f));
		const FTransform Other = FTransform(FRotator(-20.0f, 70.0f, 10.0f), FVector(-40.0f, 80.0f, 5.0f), FVector(0.5f, 1.5f, 1.0f));
		Result.BlendWith(Other, 0.5f);
		return Result;
	}

	// Replace the rotation of an existing transform.
	UFUNCTION()
	FTransform GetSetRotationTransform()
	{
		FTransform Result = FTransform(FRotator(10.0f, 20.0f, 30.0f), FVector(100.0f, -50.0f, 25.0f), FVector(1.25f, 0.75f, 2.0f));
		Result.SetRotation(FRotator(-30.0f, 15.0f, 45.0f));
		return Result;
	}

	// Observe that an identity rotator is at zero distance from itself.
	UFUNCTION()
	double EmptyAngularDistanceZero()
	{
		const FRotator Empty = FRotator(0.0f, 0.0f, 0.0f);
		return Empty.AngularDistance(Empty);
	}

	// Observe that reading the axes through a member agrees with the free function.
	UFUNCTION()
	bool AxesMemberCopyIndependence()
	{
		if (!GetAxesForward().Equals(GetAxesForwardMember()))
		{
			return false;
		}
		if (!GetAxesRight().Equals(GetAxesRightMember()))
		{
			return false;
		}
		return GetAxesUp().Equals(GetAxesUpMember());
	}

	// Observe that blending at zero alpha leaves the first transform untouched.
	UFUNCTION()
	FTransform BlendZeroAlphaKeepsA()
	{
		FTransform Result;
		const FTransform A = FTransform(FRotator(10.0f, 20.0f, 30.0f), FVector(100.0f, -50.0f, 25.0f), FVector(1.25f, 0.75f, 2.0f));
		const FTransform B = FTransform(FRotator(-20.0f, 70.0f, 10.0f), FVector(-40.0f, 80.0f, 5.0f), FVector(0.5f, 1.5f, 1.0f));
		Result.Blend(A, B, 0.0f);
		return Result;
	}
}
/** @end */

/**
 * @begin actor-authority-query-branches-execute-headless
 * @summary Authority and role branch mask collected into one integer on a replicated actor, with an unreplicated sibling that runs the same branches. C++ runs QueryAuthorityRoleMask on both and compares the mask with the native.
 */
UCLASS()
class ACoverageNetworkingAuthorityBranchActor : AActor
{
	ACoverageNetworkingAuthorityBranchActor()
	{
		SetReplicates(true);
	}

	UPROPERTY()
	int LastRoleMask = 0;

	/*
	 * Collect the four authority and role branches into one bitmask.
	 * 4 for a local role below authority and 8 for a None remote role
	 */
	UFUNCTION()
	int QueryAuthorityRoleMask()
	{
		int Mask = 0;
		ENetRole LocalRole = GetLocalRole();

		if (HasAuthority())
		{
			Mask |= 1;
		}
		if (LocalRole == ENetRole::ROLE_Authority)
		{
			Mask |= 2;
		}
		if (int(LocalRole) < int(ENetRole::ROLE_Authority))
		{
			Mask |= 4;
		}
		if (GetRemoteRole() == ENetRole::ROLE_None)
		{
			Mask |= 8;
		}

		LastRoleMask = Mask;
		return Mask;
	}
}

/*
 * The unreplicated sibling that runs the same branches with replication off, so
 * C++ can compare the two masks.
 */
UCLASS()
class ACoverageNetworkingAuthorityBranchActorUnreplicated : AActor
{
	ACoverageNetworkingAuthorityBranchActorUnreplicated()
	{
		SetReplicates(false);
	}

	UPROPERTY()
	int LastRoleMask = 0;

	/*
	 * Collect the four authority and role branches into one bitmask.
	 * 4 for a local role below authority and 8 for a None remote role
	 */
	UFUNCTION()
	int QueryAuthorityRoleMask()
	{
		int Mask = 0;
		ENetRole LocalRole = GetLocalRole();

		if (HasAuthority())
		{
			Mask |= 1;
		}
		if (LocalRole == ENetRole::ROLE_Authority)
		{
			Mask |= 2;
		}
		if (int(LocalRole) < int(ENetRole::ROLE_Authority))
		{
			Mask |= 4;
		}
		if (GetRemoteRole() == ENetRole::ROLE_None)
		{
			Mask |= 8;
		}

		LastRoleMask = Mask;
		return Mask;
	}
}
/** @end */

/**
 * @begin actor-begin-overlap
 * @summary The ActorBeginOverlap BlueprintOverride recording how many times it fired and the actor that last overlapped. C++ drives the overlap and verifies both by path. ATestOverlapTrigger is the empty sibling that C++ also.
 */
UCLASS()
class ATestOverlapReceiver : AActor
{
	UPROPERTY()
	int EventCallCount = 0;

	UPROPERTY()
	AActor LastActorRef = nullptr;

	/*
	 * WorldStory: the begin overlap override records the other actor and counts the
	 * call.
	 */
	UFUNCTION(BlueprintOverride)
	void ActorBeginOverlap(AActor OtherActor)
	{
		LastActorRef = OtherActor;
		EventCallCount += 1;
	}

	// Observe that a locally constructed receiver has not fired.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (EventCallCount != 0)
		{
			return false;
		}
		return LastActorRef == nullptr;
	}
}

// The empty trigger actor that C++ compiles alongside the receiver.
UCLASS()
class ATestOverlapTrigger : AActor
{
}
/** @end */

/**
 * @begin actor-collision-events
 * @summary The three actor-level collision delegates bound through AddUFunction. C++ broadcasts each once and verifies the binding flag and the three counts. Nothing is recorded until BeginPlay binds the delegates.
 * @topic BeginPlay
 */
UCLASS()
class ACoveragePhysicsActorCollisionEventsActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USphereComponent Sphere;

	UPROPERTY()
	int ActorHitCount = 0;

	UPROPERTY()
	int ActorBeginOverlapCount = 0;

	UPROPERTY()
	int ActorEndOverlapCount = 0;

	UPROPERTY()
	bool ActorDelegatesBound = false;

	/*
	 * WorldStory: BeginPlay configures the sphere for hits and overlaps, then binds
	 * all three actor delegates.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Sphere.SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Sphere.SetCollisionProfileName(FName("OverlapAllDynamic"));
		Sphere.SetNotifyRigidBodyCollision(true);
		Sphere.SetGenerateOverlapEvents(true);

		OnActorHit.AddUFunction(this, FName("OnActorHitEvent"));
		OnActorBeginOverlap.AddUFunction(this, FName("OnActorBeginOverlapEvent"));
		OnActorEndOverlap.AddUFunction(this, FName("OnActorEndOverlapEvent"));
		ActorDelegatesBound = true;
	}

	// Count an actor hit broadcast.
	UFUNCTION()
	void OnActorHitEvent(AActor SelfActor, AActor OtherActor, FVector NormalImpulse, const FHitResult& Hit)
	{
		ActorHitCount += 1;
	}

	// Count an actor begin overlap broadcast.
	UFUNCTION()
	void OnActorBeginOverlapEvent(AActor OverlappedActor, AActor OtherActor)
	{
		ActorBeginOverlapCount += 1;
	}

	// Count an actor end overlap broadcast.
	UFUNCTION()
	void OnActorEndOverlapEvent(AActor OverlappedActor, AActor OtherActor)
	{
		ActorEndOverlapCount += 1;
	}

	// Observe that a locally constructed actor has no counts and nothing bound.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (ActorHitCount != 0)
		{
			return false;
		}
		if (ActorBeginOverlapCount != 0)
		{
			return false;
		}
		if (ActorEndOverlapCount != 0)
		{
			return false;
		}
		if (ActorDelegatesBound)
		{
			return false;
		}
		return Sphere == nullptr;
	}
}
/** @end */

/**
 * @begin actor-end-overlap
 * @summary The ActorEndOverlap BlueprintOverride recording how many times it fired and the actor that last stopped overlapping. C++ drives the end-overlap and verifies both by path. ATestEndOverlapTrigger is the empty sibling that.
 */
UCLASS()
class ATestEndOverlapReceiver : AActor
{
	UPROPERTY()
	int EventCallCount = 0;

	UPROPERTY()
	AActor LastActorRef = nullptr;

	/*
	 * WorldStory: the end overlap override records the other actor and counts the
	 * call.
	 */
	UFUNCTION(BlueprintOverride)
	void ActorEndOverlap(AActor OtherActor)
	{
		LastActorRef = OtherActor;
		EventCallCount += 1;
	}

	// Observe that a locally constructed receiver has not fired.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (EventCallCount != 0)
		{
			return false;
		}
		return LastActorRef == nullptr;
	}
}

// The empty trigger actor that C++ compiles alongside the receiver.
UCLASS()
class ATestEndOverlapTrigger : AActor
{
}
/** @end */

/**
 * @begin actor-network-role-queries-are-visible
 * @summary HasAuthority, GetLocalRole and GetRemoteRole queried on a replicated actor, with an unreplicated sibling that runs the same query. The query returns -1 when the local authority checks fail, so C++ can tell "the bindings.
 */
UCLASS()
class ACoverageNetworkingRoleQueryActor : AActor
{
	ACoverageNetworkingRoleQueryActor()
	{
		SetReplicates(true);
	}

	// Return the remote role, but only after the local authority checks hold.
	UFUNCTION()
	int QueryRemoteRoleAfterCheckingLocalAuthority()
	{
		ENetRole LocalRole = GetLocalRole();
		if (!HasAuthority()
			|| LocalRole != ENetRole::ROLE_Authority
			|| int(LocalRole) <= int(ENetRole::ROLE_AutonomousProxy))
		{
			return -1;
		}

		return int(GetRemoteRole());
	}
}

/*
 * The unreplicated sibling that runs the same query with replication off, so C++
 * can compare the two results.
 */
UCLASS()
class ACoverageNetworkingRoleQueryActorUnreplicated : AActor
{
	ACoverageNetworkingRoleQueryActorUnreplicated()
	{
		SetReplicates(false);
	}

	// Return the remote role, but only after the local authority checks hold.
	UFUNCTION()
	int QueryRemoteRoleAfterCheckingLocalAuthority()
	{
		ENetRole LocalRole = GetLocalRole();
		if (!HasAuthority()
			|| LocalRole != ENetRole::ROLE_Authority
			|| int(LocalRole) <= int(ENetRole::ROLE_AutonomousProxy))
		{
			return -1;
		}

		return int(GetRemoteRole());
	}
}
/** @end */

/**
 * @begin actor-overlap-generated-by-movement
 * @summary The begin and end overlap overrides counted when another actor is moved into and out of the sphere, with each handler also checking that the payload names the other actor rather than this one. C++ moves the other actor.
 * @topic BeginPlay
 */
UCLASS()
class ACoveragePhysicsActorOverlapGeneratedByMovementActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USphereComponent Sphere;

	UPROPERTY()
	int ActorBeginOverlapCount = 0;

	UPROPERTY()
	int ActorEndOverlapCount = 0;

	UPROPERTY()
	bool ActorBeginPayloadMatched = false;

	UPROPERTY()
	bool ActorEndPayloadMatched = false;

	// WorldStory: BeginPlay sizes the sphere and configures it to generate overlaps.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Sphere.SetSphereRadius(75.0f);
		Sphere.SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Sphere.SetCollisionObjectType(ECollisionChannel::ECC_WorldDynamic);
		Sphere.SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Overlap);
		Sphere.SetGenerateOverlapEvents(true);
	}

	// Count a begin overlap and check the payload names the other actor.
	UFUNCTION(BlueprintOverride)
	void ActorBeginOverlap(AActor OtherActor)
	{
		ActorBeginOverlapCount += 1;
		ActorBeginPayloadMatched =
			OtherActor != nullptr
			&& OtherActor != this;
	}

	// Count an end overlap and check the payload names the other actor.
	UFUNCTION(BlueprintOverride)
	void ActorEndOverlap(AActor OtherActor)
	{
		ActorEndOverlapCount += 1;
		ActorEndPayloadMatched =
			OtherActor != nullptr
			&& OtherActor != this;
	}

	// Observe that a locally constructed actor has no counts, no payload match and no component.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (ActorBeginOverlapCount != 0)
		{
			return false;
		}
		if (ActorEndOverlapCount != 0)
		{
			return false;
		}
		if (ActorBeginPayloadMatched)
		{
			return false;
		}
		if (ActorEndPayloadMatched)
		{
			return false;
		}
		return Sphere == nullptr;
	}
}
/** @end */

/**
 * @begin actor-replication-defaults
 * @summary Default SetReplicates and SetReplicateMovement applied at instance construction, with Health marked Replicated. C++ spawns the instance and verifies both flags and the health value. The unreplicated sibling is the.
 */
UCLASS()
class ACoverageNetworkingConfigActor : AActor
{
	ACoverageNetworkingConfigActor()
	{
		SetReplicates(true);
		SetReplicateMovement(true);
	}

	UPROPERTY(Replicated)
	int Health = 100;
}

/*
 * The unreplicated sibling, whose zeroed health is the false/empty boundary that
 * C++ compares against.
 */
UCLASS()
class ACoverageNetworkingConfigActorUnreplicated : AActor
{
	ACoverageNetworkingConfigActorUnreplicated()
	{
		SetReplicates(false);
		SetReplicateMovement(false);
	}

	UPROPERTY()
	int Health = 0;
}
/** @end */

/**
 * @begin any-damage
 * @summary The AnyDamage BlueprintOverride recording the damage amount and the causer. C++ applies damage and verifies the recorded value, actor and call count by path.
 */
UCLASS()
class ATestActorAnyDamage : AActor
{
	UPROPERTY()
	int EventCallCount = 0;

	UPROPERTY()
	float LastFloatValue = 0.0;

	UPROPERTY()
	AActor LastActorRef = nullptr;

	// WorldStory: the damage override records the amount, the causer and the call.
	UFUNCTION(BlueprintOverride)
	void AnyDamage(float Damage, const UDamageType DamageType, AController InstigatedBy, AActor DamageCauser)
	{
		LastFloatValue = Damage;
		LastActorRef = DamageCauser;
		EventCallCount += 1;
	}

	// Observe that a locally constructed actor has received no damage.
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
		return LastActorRef == nullptr;
	}
}
/** @end */

/**
 * @begin begin-play
 * @summary A BeginPlay override counting how many times the engine dispatched it. C++ verifies the count is 1 after the world has begun play.
 * @topic BeginPlay
 */
UCLASS()
class ATestActorBeginPlay : AActor
{
	UPROPERTY()
	int EventCallCount = 0;

	// WorldStory: BeginPlay counts each dispatch.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		EventCallCount += 1;
	}

	// Observe that a locally constructed actor has not begun play.
	UFUNCTION()
	bool DefaultZero()
	{
		return EventCallCount == 0;
	}
}
/** @end */

/**
 * @begin begin-play-idempotent
 * @summary A BeginPlay override that must not increment a second time when the engine dispatches BeginPlay again. C++ attempts two BeginPlay dispatches and verifies the count is still 1.
 * @topic BeginPlay
 */
UCLASS()
class ATestActorBeginPlayIdempotent : AActor
{
	UPROPERTY()
	int EventCallCount = 0;

	/*
	 * WorldStory: BeginPlay counts each dispatch, and a second dispatch is expected
	 * not to happen.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		EventCallCount += 1;
	}

	// Observe that a locally constructed actor has not begun play.
	UFUNCTION()
	bool DefaultZero()
	{
		return EventCallCount == 0;
	}
}
/** @end */

/**
 * @begin character-movement-mode-query-states
 * @summary A harness that walks a UCharacterMovementComponent through every movement mode and records whether each one read back. C++ spawns the native character and runs the harness, expecting 1. A null movement component is the.
 */
UCLASS()
class UCoveragePhysicsCharacterMovementModeQueryHarness : UObject
{
	UPROPERTY()
	bool WalkingStateMatched = false;

	UPROPERTY()
	bool FallingStateMatched = false;

	UPROPERTY()
	bool SwimmingStateMatched = false;

	UPROPERTY()
	bool FlyingStateMatched = false;

	UPROPERTY()
	bool CustomStateMatched = false;

	/*
	 * Walk the movement component through every movement mode and record which ones
	 * read back.
	 * or any mode failed
	 */
	UFUNCTION()
	int Run(UCharacterMovementComponent Movement)
	{
		if (Movement == nullptr)
		{
			return 0;
		}

		Movement.SetMovementMode(EMovementMode::MOVE_Walking);
		WalkingStateMatched =
			Movement.MovementMode == EMovementMode::MOVE_Walking;

		Movement.SetMovementMode(EMovementMode::MOVE_Falling);
		FallingStateMatched =
			Movement.MovementMode == EMovementMode::MOVE_Falling;

		Movement.SetMovementMode(EMovementMode::MOVE_Swimming);
		SwimmingStateMatched =
			Movement.MovementMode == EMovementMode::MOVE_Swimming;

		Movement.SetMovementMode(EMovementMode::MOVE_Flying);
		FlyingStateMatched =
			Movement.MovementMode == EMovementMode::MOVE_Flying;

		Movement.SetMovementMode(EMovementMode::MOVE_Custom);
		CustomStateMatched =
			Movement.MovementMode == EMovementMode::MOVE_Custom;

		if (!WalkingStateMatched)
		{
			return 0;
		}
		if (!FallingStateMatched)
		{
			return 0;
		}
		if (!SwimmingStateMatched)
		{
			return 0;
		}
		if (!FlyingStateMatched)
		{
			return 0;
		}
		if (!CustomStateMatched)
		{
			return 0;
		}
		return 1;
	}

	// Observe that a fresh harness has matched nothing.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (WalkingStateMatched)
		{
			return false;
		}
		if (FallingStateMatched)
		{
			return false;
		}
		if (SwimmingStateMatched)
		{
			return false;
		}
		if (FlyingStateMatched)
		{
			return false;
		}
		return !CustomStateMatched;
	}

	// Observe that driving the harness with a null movement component reports failure.
	UFUNCTION()
	int NullMovementReturnsZero()
	{
		return Run(nullptr);
	}
}
/** @end */

/**
 * @begin character-movement-velocity-query
 * @summary A harness that writes and reads a character movement component's velocity, then queries the current acceleration. C++ runs the harness and expects 1. A null movement component is the early-out vector.
 */
UCLASS()
class UCoveragePhysicsCharacterMovementVelocityQueryHarness : UObject
{
	UPROPERTY()
	bool VelocityRoundTripped = false;

	UPROPERTY()
	bool CurrentAccelerationQueried = false;

	/*
	 * Write a velocity, read it back within a tolerance, then query the current
	 * acceleration.
	 * movement component is null or either step failed
	 */
	UFUNCTION()
	int Run(UCharacterMovementComponent Movement)
	{
		if (Movement == nullptr)
		{
			return 0;
		}

		FVector TargetVelocity = FVector(120.0f, -30.0f, 45.0f);
		Movement.Velocity = TargetVelocity;
		FVector QueriedVelocity = Movement.Velocity;
		VelocityRoundTripped =
			QueriedVelocity.X > 119.99f
			&& QueriedVelocity.X < 120.01f
			&& QueriedVelocity.Y > -30.01f
			&& QueriedVelocity.Y < -29.99f
			&& QueriedVelocity.Z > 44.99f
			&& QueriedVelocity.Z < 45.01f;

		FVector CurrentAcceleration = Movement.GetCurrentAcceleration();
		CurrentAccelerationQueried = CurrentAcceleration.Equals(FVector::ZeroVector, 0.01f);

		if (!VelocityRoundTripped)
		{
			return 0;
		}
		if (!CurrentAccelerationQueried)
		{
			return 0;
		}
		return 1;
	}

	// Observe that a fresh harness has queried nothing.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (VelocityRoundTripped)
		{
			return false;
		}
		return !CurrentAccelerationQueried;
	}

	// Observe that driving the harness with a null movement component reports failure.
	UFUNCTION()
	int NullMovementReturnsZero()
	{
		return Run(nullptr);
	}
}
/** @end */

/**
 * @begin construction-script
 * @summary A UserConstructionScript override computing the product of two editable values. C++ verifies the count and product after the first construction, then mutates the values and verifies them again.
 */
UCLASS()
class ATestActorConstructionScript : AActor
{
	UPROPERTY()
	int ConstructionCallCount = 0;

	UPROPERTY()
	int ValueA = 3;

	UPROPERTY()
	int ValueB = 4;

	UPROPERTY()
	int Product = 0;

	// WorldStory: the construction script counts each run and recomputes the product.
	UFUNCTION(BlueprintOverride)
	void UserConstructionScript()
	{
		ConstructionCallCount += 1;
		Product = ValueA * ValueB;
	}

	// Observe that a locally constructed actor has not run its construction script.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (ConstructionCallCount != 0)
		{
			return false;
		}
		return Product == 0;
	}

	// Observe that the product follows the two editable values.
	UFUNCTION()
	int DeclaredProduct()
	{
		return ValueA * ValueB;
	}
}
/** @end */
