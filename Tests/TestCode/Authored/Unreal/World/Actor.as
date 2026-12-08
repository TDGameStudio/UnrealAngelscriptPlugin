/**
 * @version v1
 * @summary World actor spawn, query, and lifecycle stories.
 * @topic Unreal
 * @topic World
 */
/**
 * @begin factories-and-transform-mutators
 * @summary FRotator and FQuat factories plus the FTransform Blend, BlendWith and SetRotation mutators. C++ runs ExecuteAndExtractStruct against each Get* entrypoint and compares the result with the native equivalent, so those names.
 * @topic Actor
 */
namespace ActorTest
{
	/**
	 * Build a rotator from three orthonormal axes.
	 *
	 * @Kind Observe
	 * @Covers Actor.FactoriesAndTransformMutators
	 * @Inputs the X, Y and Z axes of an identity basis
	 * @Return FRotator::MakeFromAxes of the identity basis
	 */
	UFUNCTION()
	FRotator GetAxesRotator()
	{
		return FRotator::MakeFromAxes(FVector(1.0f, 0.0f, 0.0f), FVector(0.0f, 1.0f, 0.0f), FVector(0.0f, 0.0f, 1.0f));
	}

	/**
	 * Read the forward vector straight off the factory result.
	 *
	 * @Kind Observe
	 * @Covers Actor.FactoriesAndTransformMutators
	 * @Inputs the identity axes rotator
	 * @Return its forward vector
	 */
	UFUNCTION()
	FVector GetAxesForward()
	{
		return GetAxesRotator().GetForwardVector();
	}

	/**
	 * Read the forward vector through a named rotator instead of the temporary.
	 *
	 * @Kind Observe
	 * @Covers Actor.FactoriesAndTransformMutators
	 * @Inputs the identity axes rotator held in a local
	 * @Return its forward vector
	 */
	UFUNCTION()
	FVector GetAxesForwardMember()
	{
		const FRotator Rotator = GetAxesRotator();
		return Rotator.GetForwardVector();
	}

	/**
	 * Read the right vector straight off the factory result.
	 *
	 * @Kind Observe
	 * @Covers Actor.FactoriesAndTransformMutators
	 * @Inputs the identity axes rotator
	 * @Return its right vector
	 */
	UFUNCTION()
	FVector GetAxesRight()
	{
		return GetAxesRotator().GetRightVector();
	}

	/**
	 * Read the right vector through a named rotator instead of the temporary.
	 *
	 * @Kind Observe
	 * @Covers Actor.FactoriesAndTransformMutators
	 * @Inputs the identity axes rotator held in a local
	 * @Return its right vector
	 */
	UFUNCTION()
	FVector GetAxesRightMember()
	{
		const FRotator Rotator = GetAxesRotator();
		return Rotator.GetRightVector();
	}

	/**
	 * Read the up vector straight off the factory result.
	 *
	 * @Kind Observe
	 * @Covers Actor.FactoriesAndTransformMutators
	 * @Inputs the identity axes rotator
	 * @Return its up vector
	 */
	UFUNCTION()
	FVector GetAxesUp()
	{
		return GetAxesRotator().GetUpVector();
	}

	/**
	 * Read the up vector through a named rotator instead of the temporary.
	 *
	 * @Kind Observe
	 * @Covers Actor.FactoriesAndTransformMutators
	 * @Inputs the identity axes rotator held in a local
	 * @Return its up vector
	 */
	UFUNCTION()
	FVector GetAxesUpMember()
	{
		const FRotator Rotator = GetAxesRotator();
		return Rotator.GetUpVector();
	}

	/**
	 * Compose two rotators.
	 *
	 * @Kind Observe
	 * @Covers Actor.FactoriesAndTransformMutators
	 * @Inputs rotator A yaw 90 and rotator B pitch 45
	 * @Return A.Compose(B)
	 */
	UFUNCTION()
	FRotator GetComposedRotator()
	{
		const FRotator A = FRotator(0.0f, 90.0f, 0.0f);
		const FRotator B = FRotator(45.0f, 0.0f, 0.0f);
		return A.Compose(B);
	}

	/**
	 * Measure the angular distance between two rotators.
	 *
	 * @Kind Observe
	 * @Covers Actor.FactoriesAndTransformMutators
	 * @Inputs an identity rotator and one yawed 90 degrees
	 * @Return the angular distance between them
	 */
	UFUNCTION()
	double GetRotatorAngularDistance()
	{
		const FRotator A = FRotator(0.0f, 0.0f, 0.0f);
		const FRotator B = FRotator(0.0f, 90.0f, 0.0f);
		return A.AngularDistance(B);
	}

	/**
	 * Build a quaternion with X as the forward axis.
	 *
	 * @Kind Observe
	 * @Covers Actor.FactoriesAndTransformMutators
	 * @Inputs the X axis direction
	 * @Return FQuat::MakeFromX
	 */
	UFUNCTION()
	FQuat GetQuatFromX()
	{
		return FQuat::MakeFromX(FVector(1.0f, 1.0f, 0.0f));
	}

	/**
	 * Build a quaternion with Y as the forward axis.
	 *
	 * @Kind Observe
	 * @Covers Actor.FactoriesAndTransformMutators
	 * @Inputs the Y axis direction
	 * @Return FQuat::MakeFromY
	 */
	UFUNCTION()
	FQuat GetQuatFromY()
	{
		return FQuat::MakeFromY(FVector(-1.0f, 1.0f, 0.0f));
	}

	/**
	 * Build a quaternion with Z as the forward axis.
	 *
	 * @Kind Observe
	 * @Covers Actor.FactoriesAndTransformMutators
	 * @Inputs the Z axis direction
	 * @Return FQuat::MakeFromZ
	 */
	UFUNCTION()
	FQuat GetQuatFromZ()
	{
		return FQuat::MakeFromZ(FVector(0.0f, 0.0f, 1.0f));
	}

	/**
	 * Build a quaternion from an X forward and a Y right axis.
	 *
	 * @Kind Observe
	 * @Covers Actor.FactoriesAndTransformMutators
	 * @Inputs the X forward and Y right directions
	 * @Return FQuat::MakeFromXY
	 */
	UFUNCTION()
	FQuat GetQuatFromXY()
	{
		return FQuat::MakeFromXY(FVector(1.0f, 1.0f, 0.0f), FVector(-1.0f, 1.0f, 0.0f));
	}

	/**
	 * Build a quaternion from an X forward and a Z up axis.
	 *
	 * @Kind Observe
	 * @Covers Actor.FactoriesAndTransformMutators
	 * @Inputs the X forward and Z up directions
	 * @Return FQuat::MakeFromXZ
	 */
	UFUNCTION()
	FQuat GetQuatFromXZ()
	{
		return FQuat::MakeFromXZ(FVector(1.0f, 1.0f, 0.0f), FVector(0.0f, 0.0f, 1.0f));
	}

	/**
	 * Build a quaternion from a Y forward and an X right axis.
	 *
	 * @Kind Observe
	 * @Covers Actor.FactoriesAndTransformMutators
	 * @Inputs the Y forward and X right directions
	 * @Return FQuat::MakeFromYX
	 */
	UFUNCTION()
	FQuat GetQuatFromYX()
	{
		return FQuat::MakeFromYX(FVector(-1.0f, 1.0f, 0.0f), FVector(1.0f, 1.0f, 0.0f));
	}

	/**
	 * Build a quaternion from a Y forward and a Z up axis.
	 *
	 * @Kind Observe
	 * @Covers Actor.FactoriesAndTransformMutators
	 * @Inputs the Y forward and Z up directions
	 * @Return FQuat::MakeFromYZ
	 */
	UFUNCTION()
	FQuat GetQuatFromYZ()
	{
		return FQuat::MakeFromYZ(FVector(-1.0f, 1.0f, 0.0f), FVector(0.0f, 0.0f, 1.0f));
	}

	/**
	 * Build a quaternion from a Z forward and an X right axis.
	 *
	 * @Kind Observe
	 * @Covers Actor.FactoriesAndTransformMutators
	 * @Inputs the Z forward and X right directions
	 * @Return FQuat::MakeFromZX
	 */
	UFUNCTION()
	FQuat GetQuatFromZX()
	{
		return FQuat::MakeFromZX(FVector(0.0f, 0.0f, 1.0f), FVector(1.0f, 1.0f, 0.0f));
	}

	/**
	 * Build a quaternion from a Z forward and a Y right axis.
	 *
	 * @Kind Observe
	 * @Covers Actor.FactoriesAndTransformMutators
	 * @Inputs the Z forward and Y right directions
	 * @Return FQuat::MakeFromZY
	 */
	UFUNCTION()
	FQuat GetQuatFromZY()
	{
		return FQuat::MakeFromZY(FVector(0.0f, 0.0f, 1.0f), FVector(-1.0f, 1.0f, 0.0f));
	}

	/**
	 * Blend two transforms into a fresh result.
	 *
	 * @Kind Observe
	 * @Covers Actor.FactoriesAndTransformMutators
	 * @Inputs transforms A and B, blended at alpha 0.25
	 * @Return the blended transform
	 */
	UFUNCTION()
	FTransform GetBlendTransform()
	{
		FTransform Result;
		const FTransform A = FTransform(FRotator(10.0f, 20.0f, 30.0f), FVector(100.0f, -50.0f, 25.0f), FVector(1.25f, 0.75f, 2.0f));
		const FTransform B = FTransform(FRotator(-20.0f, 70.0f, 10.0f), FVector(-40.0f, 80.0f, 5.0f), FVector(0.5f, 1.5f, 1.0f));
		Result.Blend(A, B, 0.25f);
		return Result;
	}

	/**
	 * Blend another transform into an existing one in place.
	 *
	 * @Kind Observe
	 * @Covers Actor.FactoriesAndTransformMutators
	 * @Inputs transform A blended towards B at alpha 0.5
	 * @Return the transform after BlendWith
	 */
	UFUNCTION()
	FTransform GetBlendWithTransform()
	{
		FTransform Result = FTransform(FRotator(10.0f, 20.0f, 30.0f), FVector(100.0f, -50.0f, 25.0f), FVector(1.25f, 0.75f, 2.0f));
		const FTransform Other = FTransform(FRotator(-20.0f, 70.0f, 10.0f), FVector(-40.0f, 80.0f, 5.0f), FVector(0.5f, 1.5f, 1.0f));
		Result.BlendWith(Other, 0.5f);
		return Result;
	}

	/**
	 * Replace the rotation of an existing transform.
	 *
	 * @Kind Observe
	 * @Covers Actor.FactoriesAndTransformMutators
	 * @Inputs transform A with its rotation replaced by (-30, 15, 45)
	 * @Return the transform after SetRotation
	 */
	UFUNCTION()
	FTransform GetSetRotationTransform()
	{
		FTransform Result = FTransform(FRotator(10.0f, 20.0f, 30.0f), FVector(100.0f, -50.0f, 25.0f), FVector(1.25f, 0.75f, 2.0f));
		Result.SetRotation(FRotator(-30.0f, 15.0f, 45.0f));
		return Result;
	}

	/**
	 * Observe that an identity rotator is at zero distance from itself.
	 *
	 * @Kind Observe
	 * @Covers Actor.FactoriesAndTransformMutators
	 * @Inputs an identity rotator compared with itself
	 * @Return the angular distance, expected to be 0
	 * @Boundary empty rotator
	 */
	UFUNCTION()
	double EmptyAngularDistanceZero()
	{
		const FRotator Empty = FRotator(0.0f, 0.0f, 0.0f);
		return Empty.AngularDistance(Empty);
	}

	/**
	 * Observe that reading the axes through a member agrees with the free function.
	 *
	 * @Kind Observe
	 * @Covers Actor.FactoriesAndTransformMutators
	 * @Inputs the free and member forward, right and up vectors
	 * @Return true when all three pairs agree
	 * @Boundary member versus free axes
	 */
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

	/**
	 * Observe that blending at zero alpha leaves the first transform untouched.
	 *
	 * @Kind Observe
	 * @Covers Actor.FactoriesAndTransformMutators
	 * @Inputs transforms A and B blended at alpha 0
	 * @Return the blended transform, expected to equal A
	 * @Boundary zero alpha
	 */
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
 * @topic Actor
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

	/**
	 * Collect the four authority and role branches into one bitmask.
	 *
	 * @Kind Observe
	 * @Covers Actor.AuthorityQueryBranchesExecuteHeadless
	 * @Inputs none
	 * @Return the mask, with bit 1 for HasAuthority, 2 for the authority local role,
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

/**
 * The unreplicated sibling that runs the same branches with replication off, so
 * C++ can compare the two masks.
 *
 * @Covers Actor.AuthorityQueryBranchesExecuteHeadless
 * @Inputs none
 * @Return an actor identical to the replicated one except for SetReplicates(false)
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

	/**
	 * Collect the four authority and role branches into one bitmask.
	 *
	 * @Kind Observe
	 * @Covers Actor.AuthorityQueryBranchesExecuteHeadless
	 * @Inputs none
	 * @Return the mask, with bit 1 for HasAuthority, 2 for the authority local role,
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
 * @topic Actor
 */
UCLASS()
class ATestOverlapReceiver : AActor
{
	UPROPERTY()
	int EventCallCount = 0;

	UPROPERTY()
	AActor LastActorRef = nullptr;

	/**
	 * WorldStory: the begin overlap override records the other actor and counts the
	 * call.
	 *
	 * @Kind WorldStory
	 * @Covers Actor.BeginOverlap
	 * @Inputs the actor that began overlapping
	 * @Return EventCallCount incremented and LastActorRef set to the trigger
	 * @Param OtherActor the actor that began overlapping
	 */
	UFUNCTION(BlueprintOverride)
	void ActorBeginOverlap(AActor OtherActor)
	{
		LastActorRef = OtherActor;
		EventCallCount += 1;
	}

	/**
	 * Observe that a locally constructed receiver has not fired.
	 *
	 * @Kind Observe
	 * @Covers Actor.BeginOverlap
	 * @Inputs a receiver that has not overlapped anything
	 * @Return true when the count is 0 and the last actor is null
	 * @Boundary local construct
	 */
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

/**
 * The empty trigger actor that C++ compiles alongside the receiver.
 *
 * @Covers Actor.BeginOverlap
 * @Inputs none
 * @Return a declared but empty actor used as the overlap trigger
 */
UCLASS()
class ATestOverlapTrigger : AActor
{
}
/** @end */
/**
 * @begin actor-collision-events
 * @summary The three actor-level collision delegates bound through AddUFunction. C++ broadcasts each once and verifies the binding flag and the three counts. Nothing is recorded until BeginPlay binds the delegates.
 * @topic Actor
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

	/**
	 * WorldStory: BeginPlay configures the sphere for hits and overlaps, then binds
	 * all three actor delegates.
	 *
	 * @Kind WorldStory
	 * @Covers Actor.CollisionEvents
	 * @Inputs a default-attached USphereComponent
	 * @Return ActorDelegatesBound true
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

	/**
	 * Count an actor hit broadcast.
	 *
	 * @Kind EventHandler
	 * @Covers Actor.CollisionEvents
	 * @Inputs both actors, the impulse and the hit result
	 * @Return ActorHitCount incremented
	 * @Param SelfActor the actor that was hit
	 * @Param OtherActor the other actor in the hit
	 * @Param NormalImpulse the impulse delivered by the hit
	 * @Param Hit the hit result
	 */
	UFUNCTION()
	void OnActorHitEvent(AActor SelfActor, AActor OtherActor, FVector NormalImpulse, const FHitResult& Hit)
	{
		ActorHitCount += 1;
	}

	/**
	 * Count an actor begin overlap broadcast.
	 *
	 * @Kind EventHandler
	 * @Covers Actor.CollisionEvents
	 * @Inputs the overlapped actor and the other actor
	 * @Return ActorBeginOverlapCount incremented
	 * @Param OverlappedActor the actor that was overlapped
	 * @Param OtherActor the other actor in the overlap
	 */
	UFUNCTION()
	void OnActorBeginOverlapEvent(AActor OverlappedActor, AActor OtherActor)
	{
		ActorBeginOverlapCount += 1;
	}

	/**
	 * Count an actor end overlap broadcast.
	 *
	 * @Kind EventHandler
	 * @Covers Actor.CollisionEvents
	 * @Inputs the overlapped actor and the other actor
	 * @Return ActorEndOverlapCount incremented
	 * @Param OverlappedActor the actor that was overlapped
	 * @Param OtherActor the other actor in the overlap
	 */
	UFUNCTION()
	void OnActorEndOverlapEvent(AActor OverlappedActor, AActor OtherActor)
	{
		ActorEndOverlapCount += 1;
	}

	/**
	 * Observe that a locally constructed actor has no counts and nothing bound.
	 *
	 * @Kind Observe
	 * @Covers Actor.CollisionEvents
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when all counts are 0, the flag is clear and Sphere is null
	 * @Boundary null default component
	 */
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
 * @topic Actor
 */
UCLASS()
class ATestEndOverlapReceiver : AActor
{
	UPROPERTY()
	int EventCallCount = 0;

	UPROPERTY()
	AActor LastActorRef = nullptr;

	/**
	 * WorldStory: the end overlap override records the other actor and counts the
	 * call.
	 *
	 * @Kind WorldStory
	 * @Covers Actor.EndOverlap
	 * @Inputs the actor that stopped overlapping
	 * @Return EventCallCount incremented and LastActorRef set to the trigger
	 * @Param OtherActor the actor that stopped overlapping
	 */
	UFUNCTION(BlueprintOverride)
	void ActorEndOverlap(AActor OtherActor)
	{
		LastActorRef = OtherActor;
		EventCallCount += 1;
	}

	/**
	 * Observe that a locally constructed receiver has not fired.
	 *
	 * @Kind Observe
	 * @Covers Actor.EndOverlap
	 * @Inputs a receiver that has not ended an overlap
	 * @Return true when the count is 0 and the last actor is null
	 * @Boundary local construct
	 */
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

/**
 * The empty trigger actor that C++ compiles alongside the receiver.
 *
 * @Covers Actor.EndOverlap
 * @Inputs none
 * @Return a declared but empty actor used as the overlap trigger
 */
UCLASS()
class ATestEndOverlapTrigger : AActor
{
}
/** @end */
/**
 * @begin actor-network-role-queries-are-visible
 * @summary HasAuthority, GetLocalRole and GetRemoteRole queried on a replicated actor, with an unreplicated sibling that runs the same query. The query returns -1 when the local authority checks fail, so C++ can tell "the bindings.
 * @topic Actor
 */
UCLASS()
class ACoverageNetworkingRoleQueryActor : AActor
{
	ACoverageNetworkingRoleQueryActor()
	{
		SetReplicates(true);
	}

	/**
	 * Return the remote role, but only after the local authority checks hold.
	 *
	 * @Kind Observe
	 * @Covers Actor.NetworkRoleQueriesAreVisible
	 * @Inputs none
	 * @Return the remote role as an integer, or -1 when any local authority check fails
	 */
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

/**
 * The unreplicated sibling that runs the same query with replication off, so C++
 * can compare the two results.
 *
 * @Covers Actor.NetworkRoleQueriesAreVisible
 * @Inputs none
 * @Return an actor identical to the replicated one except for SetReplicates(false)
 */
UCLASS()
class ACoverageNetworkingRoleQueryActorUnreplicated : AActor
{
	ACoverageNetworkingRoleQueryActorUnreplicated()
	{
		SetReplicates(false);
	}

	/**
	 * Return the remote role, but only after the local authority checks hold.
	 *
	 * @Kind Observe
	 * @Covers Actor.NetworkRoleQueriesAreVisible
	 * @Inputs none
	 * @Return the remote role as an integer, or -1 when any local authority check fails
	 */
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
 * @topic Actor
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

	/**
	 * WorldStory: BeginPlay sizes the sphere and configures it to generate overlaps.
	 *
	 * @Kind WorldStory
	 * @Covers Actor.OverlapGeneratedByMovement
	 * @Inputs a default-attached USphereComponent
	 * @Return the sphere left generating overlap events
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Sphere.SetSphereRadius(75.0f);
		Sphere.SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Sphere.SetCollisionObjectType(ECollisionChannel::ECC_WorldDynamic);
		Sphere.SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Overlap);
		Sphere.SetGenerateOverlapEvents(true);
	}

	/**
	 * Count a begin overlap and check the payload names the other actor.
	 *
	 * @Kind EventHandler
	 * @Covers Actor.OverlapGeneratedByMovement
	 * @Inputs the actor that began overlapping
	 * @Return ActorBeginOverlapCount incremented and the payload flag set from the other actor
	 * @Param OtherActor the actor that began overlapping
	 */
	UFUNCTION(BlueprintOverride)
	void ActorBeginOverlap(AActor OtherActor)
	{
		ActorBeginOverlapCount += 1;
		ActorBeginPayloadMatched =
			OtherActor != nullptr
			&& OtherActor != this;
	}

	/**
	 * Count an end overlap and check the payload names the other actor.
	 *
	 * @Kind EventHandler
	 * @Covers Actor.OverlapGeneratedByMovement
	 * @Inputs the actor that stopped overlapping
	 * @Return ActorEndOverlapCount incremented and the payload flag set from the other actor
	 * @Param OtherActor the actor that stopped overlapping
	 */
	UFUNCTION(BlueprintOverride)
	void ActorEndOverlap(AActor OtherActor)
	{
		ActorEndOverlapCount += 1;
		ActorEndPayloadMatched =
			OtherActor != nullptr
			&& OtherActor != this;
	}

	/**
	 * Observe that a locally constructed actor has no counts, no payload match and no component.
	 *
	 * @Kind Observe
	 * @Covers Actor.OverlapGeneratedByMovement
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when both counts are 0, both flags are clear and Sphere is null
	 * @Boundary null default component
	 */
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
 * @topic Actor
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

/**
 * The unreplicated sibling, whose zeroed health is the false/empty boundary that
 * C++ compares against.
 *
 * @Covers Actor.ReplicationDefaults
 * @Inputs none
 * @Return an actor with replication and movement replication off and Health 0
 * @Boundary unreplicated defaults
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
 * @topic Actor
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

	/**
	 * WorldStory: the damage override records the amount, the causer and the call.
	 *
	 * @Kind WorldStory
	 * @Covers Actor.AnyDamage
	 * @Inputs the damage amount, its type, the instigating controller and the causer
	 * @Return LastFloatValue 55, LastActorRef the causer, EventCallCount 1
	 * @Param Damage the amount of damage applied
	 * @Param DamageType the type of damage applied
	 * @Param InstigatedBy the controller that instigated the damage
	 * @Param DamageCauser the actor that caused the damage
	 */
	UFUNCTION(BlueprintOverride)
	void AnyDamage(float Damage, const UDamageType DamageType, AController InstigatedBy, AActor DamageCauser)
	{
		LastFloatValue = Damage;
		LastActorRef = DamageCauser;
		EventCallCount += 1;
	}

	/**
	 * Observe that a locally constructed actor has received no damage.
	 *
	 * @Kind Observe
	 * @Covers Actor.AnyDamage
	 * @Inputs an actor that has not been damaged
	 * @Return true when the count is 0, the value is 0 and the causer is null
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
		return LastActorRef == nullptr;
	}
}
/** @end */
/**
 * @begin begin-play
 * @summary A BeginPlay override counting how many times the engine dispatched it. C++ verifies the count is 1 after the world has begun play.
 * @topic Actor
 */
UCLASS()
class ATestActorBeginPlay : AActor
{
	UPROPERTY()
	int EventCallCount = 0;

	/**
	 * WorldStory: BeginPlay counts each dispatch.
	 *
	 * @Kind WorldStory
	 * @Covers Actor.BeginPlay
	 * @Inputs none
	 * @Return EventCallCount == 1 after the world has begun play
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		EventCallCount += 1;
	}

	/**
	 * Observe that a locally constructed actor has not begun play.
	 *
	 * @Kind Observe
	 * @Covers Actor.BeginPlay
	 * @Inputs an actor that has not begun play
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
 * @begin begin-play-idempotent
 * @summary A BeginPlay override that must not increment a second time when the engine dispatches BeginPlay again. C++ attempts two BeginPlay dispatches and verifies the count is still 1.
 * @topic Actor
 */
UCLASS()
class ATestActorBeginPlayIdempotent : AActor
{
	UPROPERTY()
	int EventCallCount = 0;

	/**
	 * WorldStory: BeginPlay counts each dispatch, and a second dispatch is expected
	 * not to happen.
	 *
	 * @Kind WorldStory
	 * @Covers Actor.BeginPlayIdempotent
	 * @Inputs none
	 * @Return EventCallCount == 1 even after two dispatch attempts
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		EventCallCount += 1;
	}

	/**
	 * Observe that a locally constructed actor has not begun play.
	 *
	 * @Kind Observe
	 * @Covers Actor.BeginPlayIdempotent
	 * @Inputs an actor that has not begun play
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
 * @begin character-movement-mode-query-states
 * @summary A harness that walks a UCharacterMovementComponent through every movement mode and records whether each one read back. C++ spawns the native character and runs the harness, expecting 1. A null movement component is the.
 * @topic Actor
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

	/**
	 * Walk the movement component through every movement mode and record which ones
	 * read back.
	 *
	 * @Kind Observe
	 * @Covers Actor.CharacterMovementModeQueryStates
	 * @Inputs a character movement component
	 * @Return 1 when all five modes read back, 0 when the movement component is null
	 * or any mode failed
	 * @Param Movement the movement component to drive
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

	/**
	 * Observe that a fresh harness has matched nothing.
	 *
	 * @Kind Observe
	 * @Covers Actor.CharacterMovementModeQueryStates
	 * @Inputs a harness that has not been run
	 * @Return true when all five flags are clear
	 * @Boundary local construct
	 */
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

	/**
	 * Observe that driving the harness with a null movement component reports failure.
	 *
	 * @Kind Observe
	 * @Covers Actor.CharacterMovementModeQueryStates
	 * @Inputs a null movement component
	 * @Return Run(nullptr), expected to be 0
	 * @Boundary null movement
	 */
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
 * @topic Actor
 */
UCLASS()
class UCoveragePhysicsCharacterMovementVelocityQueryHarness : UObject
{
	UPROPERTY()
	bool VelocityRoundTripped = false;

	UPROPERTY()
	bool CurrentAccelerationQueried = false;

	/**
	 * Write a velocity, read it back within a tolerance, then query the current
	 * acceleration.
	 *
	 * @Kind Observe
	 * @Covers Actor.CharacterMovementVelocityQuery
	 * @Inputs a character movement component
	 * @Return 1 when the velocity read back and the acceleration was queried, 0 when the
	 * movement component is null or either step failed
	 * @Param Movement the movement component to drive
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

	/**
	 * Observe that a fresh harness has queried nothing.
	 *
	 * @Kind Observe
	 * @Covers Actor.CharacterMovementVelocityQuery
	 * @Inputs a harness that has not been run
	 * @Return true when both flags are clear
	 * @Boundary local construct
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (VelocityRoundTripped)
		{
			return false;
		}
		return !CurrentAccelerationQueried;
	}

	/**
	 * Observe that driving the harness with a null movement component reports failure.
	 *
	 * @Kind Observe
	 * @Covers Actor.CharacterMovementVelocityQuery
	 * @Inputs a null movement component
	 * @Return Run(nullptr), expected to be 0
	 * @Boundary null movement
	 */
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
 * @topic Actor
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

	/**
	 * WorldStory: the construction script counts each run and recomputes the product.
	 *
	 * @Kind WorldStory
	 * @Covers Actor.ConstructionScript
	 * @Inputs none
	 * @Return ConstructionCallCount 1 with Product 12, then 2 with Product 30 once the values change
	 */
	UFUNCTION(BlueprintOverride)
	void UserConstructionScript()
	{
		ConstructionCallCount += 1;
		Product = ValueA * ValueB;
	}

	/**
	 * Observe that a locally constructed actor has not run its construction script.
	 *
	 * @Kind Observe
	 * @Covers Actor.ConstructionScript
	 * @Inputs an actor whose construction script has not run
	 * @Return true when the count is 0 and the product is 0
	 * @Boundary local construct
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (ConstructionCallCount != 0)
		{
			return false;
		}
		return Product == 0;
	}

	/**
	 * Observe that the product follows the two editable values.
	 *
	 * @Kind Observe
	 * @Covers Actor.ConstructionScript
	 * @Inputs the declared values 3 and 4
	 * @Return ValueA * ValueB
	 */
	UFUNCTION()
	int DeclaredProduct()
	{
		return ValueA * ValueB;
	}
}
/** @end */
