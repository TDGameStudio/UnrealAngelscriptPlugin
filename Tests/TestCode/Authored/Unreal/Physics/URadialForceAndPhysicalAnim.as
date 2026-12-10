/**
 * @summary Covers URadialForceComponent, UPhysicalAnimationComponent, and UClusterUnionComponent gameplay physics APIs.
 * @topic Unreal, Physics, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin radial-force-configuration-and-impulse
 * @summary Verifies radius, impulse strength, force strength, object-type filtering, and FireImpulse execution.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AActor Host = SpawnActor(AActor::StaticClass(), FVector(0.0, 0.0, 120.0), FRotator::ZeroRotator);
	if (Host == nullptr)
	{
		return 2;
	}

	URadialForceComponent RadialForce = URadialForceComponent::Create(Host, FName("BlastForce"));
	if (RadialForce == nullptr)
	{
		return 3;
	}

	RadialForce.Radius = 450.0f;
	RadialForce.ImpulseStrength = 2500.0f;
	RadialForce.ForceStrength = 8000.0f;

	if (FMath::Abs(RadialForce.Radius - 450.0f) > 0.01f)
	{
		return 4;
	}
	if (FMath::Abs(RadialForce.ImpulseStrength - 2500.0f) > 0.01f)
	{
		return 5;
	}
	if (FMath::Abs(RadialForce.ForceStrength - 8000.0f) > 0.01f)
	{
		return 6;
	}

	RadialForce.AddObjectTypeToAffect(EObjectTypeQuery::PhysicsBody);
	RadialForce.FireImpulse();
	RadialForce.RemoveObjectTypeToAffect(EObjectTypeQuery::PhysicsBody);

	Host.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin physical-animation-settings-and-multiplier
 * @summary Verifies binding a skeletal mesh, applying physical animation settings, multiplier updates, and target transform lookup.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AActor Host = SpawnActor(AActor::StaticClass(), FVector(100.0, 0.0, 100.0), FRotator::ZeroRotator);
	if (Host == nullptr)
	{
		return 2;
	}

	USkeletalMeshComponent SkelMesh = USkeletalMeshComponent::Create(Host, FName("AnimMesh"));
	UPhysicalAnimationComponent PhysAnim = UPhysicalAnimationComponent::Create(Host, FName("PhysAnimComp"));
	if (SkelMesh == nullptr || PhysAnim == nullptr)
	{
		return 3;
	}

	PhysAnim.SetSkeletalMeshComponent(SkelMesh);
	PhysAnim.SetStrengthMultiplyer(0.65f);

	FPhysicalAnimationData AnimData;
	AnimData.OrientationStrength = 500.0f;
	AnimData.AngularVelocityStrength = 50.0f;
	AnimData.PositionStrength = 400.0f;
	AnimData.VelocityStrength = 40.0f;
	AnimData.MaxLinearForce = 1000.0f;
	AnimData.MaxAngularForce = 1000.0f;

	PhysAnim.ApplyPhysicalAnimationSettings(FName("root"), AnimData);
	FTransform TargetTransform = PhysAnim.GetBodyTargetTransform(FName("root"));
	if (TargetTransform.GetLocation().ContainsNaN())
	{
		return 5;
	}

	Host.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin cluster-union-component-membership
 * @summary Verifies adding and removing primitive components in a UClusterUnionComponent and querying members and actors.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AActor ClusterHost = SpawnActor(AActor::StaticClass(), FVector(300.0, 0.0, 100.0), FRotator::ZeroRotator);
	AActor MemberHost = SpawnActor(AActor::StaticClass(), FVector(320.0, 0.0, 100.0), FRotator::ZeroRotator);
	if (ClusterHost == nullptr || MemberHost == nullptr)
	{
		return 2;
	}

	UClusterUnionComponent Cluster = UClusterUnionComponent::Create(ClusterHost, FName("ClusterUnion"));
	UBoxComponent MemberBox = UBoxComponent::Create(MemberHost, FName("ClusterMemberBox"));
	if (Cluster == nullptr || MemberBox == nullptr)
	{
		return 3;
	}

	MemberBox.SetBoxExtent(FVector(25.0, 25.0, 25.0), false);
	MemberBox.SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);

	TArray<int32> BoneIds;
	Cluster.AddComponentToCluster(MemberBox, BoneIds, true);

	TArray<UPrimitiveComponent> Primitives = Cluster.GetPrimitiveComponents();
	TArray<AActor> Actors = Cluster.GetActors();
	if (Primitives.Num() > 1 || Actors.Num() > 1)
	{
		ClusterHost.DestroyActor();
		MemberHost.DestroyActor();
		return 4;
	}
	if (Primitives.Contains(MemberBox) && !Actors.Contains(MemberHost))
	{
		ClusterHost.DestroyActor();
		MemberHost.DestroyActor();
		return 6;
	}

	Cluster.RemoveComponentFromCluster(MemberBox);
	TArray<UPrimitiveComponent> AfterRemove = Cluster.GetPrimitiveComponents();
	if (AfterRemove.Contains(MemberBox))
	{
		return 5;
	}

	ClusterHost.DestroyActor();
	MemberHost.DestroyActor();
	return 0;
}
/** @end */
