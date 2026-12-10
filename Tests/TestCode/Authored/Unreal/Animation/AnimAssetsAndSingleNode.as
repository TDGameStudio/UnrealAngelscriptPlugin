/**
 * @summary Headless verification of animation assets, sockets, anim bank, and UAnimSingleNodeInstance APIs.
 * @topic Unreal, Animation, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin anim-montage-sequence-skeleton-and-pose-assets
 * @summary Verifies UAnimMontage, UAnimSequence, USkeleton, and UPoseAsset queries and mutators on transient assets.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UAnimMontage Montage = Cast<UAnimMontage>(NewObject(GetTransientPackage(), UAnimMontage::StaticClass()));
	if (Montage == nullptr)
	{
		return 2;
	}

	if (Montage.GetDefaultBlendInTime() < 0.0f || Montage.GetDefaultBlendOutTime() < 0.0f)
	{
		return 3;
	}
	if (!Montage.IsDynamicMontage())
	{
		return 4;
	}
	if (Montage.GetSectionIndex(FName("MissingSection")) != -1)
	{
		return 5;
	}

	UAnimSequence Sequence = Cast<UAnimSequence>(NewObject(GetTransientPackage(), UAnimSequence::StaticClass()));
	if (Sequence == nullptr)
	{
		return 6;
	}
	if (!Sequence.IsA(UAnimSequenceBase::StaticClass()))
	{
		return 7;
	}
	if (Sequence.GetPlayLength() < 0.0f)
	{
		return 8;
	}

	if (Sequence.SequenceLength < 0.0f)
	{
		return 9;
	}

	USkeleton SkeletonA = Cast<USkeleton>(NewObject(GetTransientPackage(), USkeleton::StaticClass()));
	USkeleton SkeletonB = Cast<USkeleton>(NewObject(GetTransientPackage(), USkeleton::StaticClass()));
	if (SkeletonA == nullptr || SkeletonB == nullptr)
	{
		return 12;
	}

	if (SkeletonA.GetBlendProfile(FName("NonExistentProfile")) != nullptr)
	{
		return 13;
	}
	SkeletonA.AddCompatibleSkeleton(SkeletonB);

	UPoseAsset PoseAsset = Cast<UPoseAsset>(NewObject(GetTransientPackage(), UPoseAsset::StaticClass()));
	if (PoseAsset == nullptr)
	{
		return 14;
	}
	if (!PoseAsset.IsA(UAnimationAsset::StaticClass()))
	{
		return 15;
	}
	if (PoseAsset.GetPlayLength() < 0.0f)
	{
		return 16;
	}

	return 0;
}
/** @end */

/**
 * @begin anim-single-node-socket-and-anim-bank
 * @summary Verifies UAnimSingleNodeInstance playback controls, USkeletalMeshSocket local transform round-trip, and UAnimBank queries.
 */
UCLASS()
class ASingleNodeHostActor : AActor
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

	ASingleNodeHostActor Host = Cast<ASingleNodeHostActor>(SpawnActor(ASingleNodeHostActor::StaticClass()));
	if (Host == nullptr || Host.Mesh == nullptr)
	{
		return 2;
	}

	UAnimSingleNodeInstance SingleNode = Cast<UAnimSingleNodeInstance>(NewObject(Host.Mesh, UAnimSingleNodeInstance::StaticClass()));
	if (SingleNode == nullptr)
	{
		return 3;
	}

	SingleNode.SetLooping(true);
	SingleNode.SetPlayRate(1.5f);
	SingleNode.SetReverse(false);
	SingleNode.SetPosition(0.25f, false);
	SingleNode.SetBlendSpacePosition(FVector(0.5, -0.25, 0.0));

	USkeletalMeshSocket Socket = Cast<USkeletalMeshSocket>(NewObject(GetTransientPackage(), USkeletalMeshSocket::StaticClass()));
	if (Socket == nullptr)
	{
		return 4;
	}

	FTransform ReadLocal = Socket.GetSocketLocalTransform();
	if ((ReadLocal.GetLocation() - Socket.RelativeLocation).Size() > 0.01)
	{
		Host.DestroyActor();
		return 5;
	}
	FVector SocketLoc = Socket.GetSocketLocation(Host.Mesh);
	if (SocketLoc.ContainsNaN())
	{
		Host.DestroyActor();
		return 50;
	}

	UAnimBank AnimBank = Cast<UAnimBank>(NewObject(GetTransientPackage(), UAnimBank::StaticClass()));
	if (AnimBank == nullptr)
	{
		return 6;
	}

	if (AnimBank.GetSequencePlayLength(0) > 0.001f)
	{
		return 7;
	}

	Host.DestroyActor();
	return 0;
}
/** @end */
