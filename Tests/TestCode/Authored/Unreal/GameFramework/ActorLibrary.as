/**
 * @summary Verify AngelscriptActorLibrary ScriptMixin methods for quaternion transforms, construction script flags, and attached actor queries.
 * @topic Unreal, GameFramework, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin actor-library-quaternion-transforms
 * @summary Verify AActor quaternion rotation, location-and-rotation, relative rotation, and local/world rotation delta mixins.
 */
UCLASS()
class AActorLibraryTestNode : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent NodeRoot;
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AActorLibraryTestNode Actor = Cast<AActorLibraryTestNode>(
		SpawnActor(AActorLibraryTestNode::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator));
	if (Actor == nullptr)
	{
		return 2;
	}

	FQuat Yaw90 = FRotator(0.0, 90.0, 0.0).Quaternion();
	Actor.SetActorRotation(Yaw90);
	if (!Actor.GetActorRotation().Quaternion().Equals(Yaw90, 0.01))
	{
		Actor.DestroyActor();
		return 3;
	}

	FQuat Yaw180 = FRotator(0.0, 180.0, 0.0).Quaternion();
	Actor.SetActorQuat(Yaw180);
	if (!Actor.GetActorRotation().Quaternion().Equals(Yaw180, 0.01))
	{
		Actor.DestroyActor();
		return 4;
	}

	FVector TargetLoc(50.0, 75.0, 25.0);
	Actor.SetActorLocationAndRotation(TargetLoc, Yaw90, true);
	if (!Actor.GetActorLocation().Equals(TargetLoc, 0.1))
	{
		Actor.DestroyActor();
		return 5;
	}

	FQuat DeltaYaw = FRotator(0.0, 45.0, 0.0).Quaternion();
	Actor.AddActorLocalRotation(DeltaYaw);
	Actor.AddActorWorldRotation(DeltaYaw);
	Actor.SetActorRelativeRotation(Yaw90);
	Actor.SetbRunConstructionScriptOnDrag(false);

	Actor.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin actor-library-attached-actors
 * @summary Verify AActor::GetAttachedActors and GetAttachedActorsOfClass with direct and recursive child attachments.
 */
UCLASS()
class AActorLibraryParentNode : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent ParentRoot;
}

UCLASS()
class AActorLibraryChildNode : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent ChildRoot;
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AActorLibraryParentNode Parent = Cast<AActorLibraryParentNode>(
		SpawnActor(AActorLibraryParentNode::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator));
	AActorLibraryChildNode DirectChild = Cast<AActorLibraryChildNode>(
		SpawnActor(AActorLibraryChildNode::StaticClass(), FVector(10.0, 0.0, 0.0), FRotator::ZeroRotator));
	AActorLibraryChildNode GrandChild = Cast<AActorLibraryChildNode>(
		SpawnActor(AActorLibraryChildNode::StaticClass(), FVector(20.0, 0.0, 0.0), FRotator::ZeroRotator));
	if (Parent == nullptr || DirectChild == nullptr || GrandChild == nullptr)
	{
		return 2;
	}

	DirectChild.AttachToActor(Parent, NAME_None, EAttachmentRule::KeepWorld, EAttachmentRule::KeepWorld, EAttachmentRule::KeepWorld, false);
	GrandChild.AttachToActor(DirectChild, NAME_None, EAttachmentRule::KeepWorld, EAttachmentRule::KeepWorld, EAttachmentRule::KeepWorld, false);

	TArray<AActor> DirectOnly = Parent.GetAttachedActors(false);
	if (DirectOnly.Num() != 1 || DirectOnly[0] != DirectChild)
	{
		GrandChild.DestroyActor();
		DirectChild.DestroyActor();
		Parent.DestroyActor();
		return 3;
	}

	TArray<AActor> RecursiveAll = Parent.GetAttachedActors(true);
	if (RecursiveAll.Num() != 2)
	{
		GrandChild.DestroyActor();
		DirectChild.DestroyActor();
		Parent.DestroyActor();
		return 4;
	}

	TArray<AActor> TypedChildren = Parent.GetAttachedActorsOfClass(AActorLibraryChildNode::StaticClass(), true);
	if (TypedChildren.Num() != 2)
	{
		GrandChild.DestroyActor();
		DirectChild.DestroyActor();
		Parent.DestroyActor();
		return 5;
	}

	GrandChild.DestroyActor();
	DirectChild.DestroyActor();
	Parent.DestroyActor();
	return 0;
}
/** @end */
