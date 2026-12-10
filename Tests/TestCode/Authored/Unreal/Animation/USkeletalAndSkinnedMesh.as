/**
 * @summary Headless verification of USkeletalMeshComponent, USkinnedMeshComponent, and UPoseableMeshComponent APIs.
 * @topic Unreal, Animation, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin skeletal-mesh-asset-mode-morphs-and-physics
 * @summary Verifies USkeletalMeshComponent asset assignment, anim instance class, animation mode, morph targets, pose snapshot, cloth, and physics blend APIs.
 */
UCLASS()
class ASkeletalMeshHostActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach = Root)
	USkeletalMeshComponent Mesh;
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	ASkeletalMeshHostActor Host = Cast<ASkeletalMeshHostActor>(SpawnActor(ASkeletalMeshHostActor::StaticClass()));
	if (Host == nullptr || Host.Mesh == nullptr)
	{
		return 2;
	}

	USkeletalMeshComponent Mesh = Host.Mesh;
	USkeletalMesh Asset = Cast<USkeletalMesh>(NewObject(GetTransientPackage(), USkeletalMesh::StaticClass()));
	if (Asset == nullptr)
	{
		return 3;
	}

	Mesh.SetSkeletalMeshAsset(Asset);
	if (Mesh.GetSkeletalMeshAsset() != Asset)
	{
		return 4;
	}

	Mesh.SetAnimationMode(EAnimationMode::AnimationSingleNode, false);
	Mesh.SetAnimationMode(EAnimationMode::AnimationBlueprint, false);
	Mesh.SetAnimInstanceClass(UAnimInstance::StaticClass());

	Mesh.SetMorphTarget(FName("Smile"), 0.75f, false);
	if (FMath::Abs(Mesh.GetMorphTarget(FName("Smile")) - 0.75f) > 0.001f)
	{
		return 5;
	}

	Mesh.ClearMorphTargets();
	if (FMath::Abs(Mesh.GetMorphTarget(FName("Smile"))) > 0.001f)
	{
		return 6;
	}

	Mesh.SetAllowClothActors(false);
	Mesh.SetAllowClothActors(true);
	Mesh.SetAllBodiesSimulatePhysics(false);
	Mesh.SetPhysicsBlendWeight(0.5f);

	Mesh.SetSkeletalMeshAsset(nullptr);
	if (Mesh.GetSkeletalMeshAsset() != nullptr)
	{
		return 7;
	}

	FPoseSnapshot Snapshot;
	Mesh.SnapshotPose(Snapshot);

	Host.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin skinned-mesh-bone-queries-and-leader-pose
 * @summary Verifies USkinnedMeshComponent bone count, index, name, parent, hide state, and leader pose component linking.
 */
UCLASS()
class ASkinnedPairHostActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach = Root)
	USkeletalMeshComponent LeaderMesh;

	UPROPERTY(DefaultComponent, Attach = Root)
	USkeletalMeshComponent FollowerMesh;
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	ASkinnedPairHostActor Host = Cast<ASkinnedPairHostActor>(SpawnActor(ASkinnedPairHostActor::StaticClass()));
	if (Host == nullptr || Host.LeaderMesh == nullptr || Host.FollowerMesh == nullptr)
	{
		return 2;
	}

	USkinnedMeshComponent Leader = Host.LeaderMesh;
	USkinnedMeshComponent Follower = Host.FollowerMesh;

	if (Leader.GetNumBones() != 0)
	{
		return 3;
	}
	if (Leader.GetBoneIndex(FName("Root")) != -1)
	{
		return 4;
	}
	if (Leader.GetBoneName(0) != NAME_None)
	{
		return 5;
	}
	if (Leader.GetParentBone(FName("Root")) != NAME_None)
	{
		return 6;
	}

	Leader.HideBoneByName(FName("Root"), EPhysBodyOp::PBO_None);
	if (Leader.IsBoneHiddenByName(FName("Root")))
	{
		return 7;
	}

	Follower.SetLeaderPoseComponent(Leader, false, false);
	Follower.SetLeaderPoseComponent(nullptr, false, false);

	Host.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin poseable-mesh-bone-transforms-and-copy
 * @summary Verifies UPoseableMeshComponent SetBoneTransformByName, GetBoneTransformByName, ResetBoneTransformByName, and CopyPoseFromSkeletalComponent.
 */
UCLASS()
class APoseableHostActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach = Root)
	USkeletalMeshComponent SourceMesh;

	UPROPERTY(DefaultComponent, Attach = Root)
	UPoseableMeshComponent PoseableMesh;
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	APoseableHostActor Host = Cast<APoseableHostActor>(SpawnActor(APoseableHostActor::StaticClass()));
	if (Host == nullptr || Host.SourceMesh == nullptr || Host.PoseableMesh == nullptr)
	{
		return 2;
	}

	UPoseableMeshComponent Poseable = Host.PoseableMesh;
	FTransform TargetTransform;
	TargetTransform.SetLocation(FVector(10.0, 20.0, 30.0));

	Poseable.SetBoneTransformByName(FName("MissingBone"), TargetTransform, EBoneSpaces::ComponentSpace);
	FTransform ReadBack = Poseable.GetBoneTransformByName(FName("MissingBone"), EBoneSpaces::ComponentSpace);
	if (ReadBack.GetScale3D().SizeSquared() <= 0.0)
	{
		return 3;
	}

	Poseable.ResetBoneTransformByName(FName("MissingBone"));
	Poseable.CopyPoseFromSkeletalComponent(Host.SourceMesh);

	Host.DestroyActor();
	return 0;
}
/** @end */
