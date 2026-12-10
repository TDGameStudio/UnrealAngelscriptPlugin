/**
 * @summary Verify AngelscriptComponentLibrary ScriptMixin methods for USceneComponent relative/world quaternion transforms, attachment, and bounds.
 * @topic Unreal, GameFramework, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin component-library-transforms-and-quaternions
 * @summary Verify USceneComponent relative getters, quaternion setters, rotation deltas, socket quaternion, and bounds mixins.
 */
UCLASS()
class AComponentLibraryHostActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent HostRoot;

	UPROPERTY(DefaultComponent, Attach = HostRoot)
	USceneComponent ChildComp;
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AComponentLibraryHostActor Host = Cast<AComponentLibraryHostActor>(
		SpawnActor(AComponentLibraryHostActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator));
	if (Host == nullptr || Host.HostRoot == nullptr || Host.ChildComp == nullptr)
	{
		return 2;
	}

	FQuat Yaw90 = FRotator(0.0, 90.0, 0.0).Quaternion();
	Host.ChildComp.SetRelativeLocationAndRotation(FVector(10.0, 20.0, 30.0), Yaw90);
	if (!Host.ChildComp.GetRelativeLocation().Equals(FVector(10.0, 20.0, 30.0), 0.1))
	{
		Host.DestroyActor();
		return 3;
	}

	FRotator RelRot = Host.ChildComp.GetRelativeRotation();
	if (FMath::Abs(RelRot.Yaw - 90.0) > 1.0)
	{
		Host.DestroyActor();
		return 4;
	}

	FVector RelScale = Host.ChildComp.GetRelativeScale3D();
	if (!RelScale.Equals(FVector(1.0, 1.0, 1.0), 0.01))
	{
		Host.DestroyActor();
		return 5;
	}

	FQuat DeltaQuat = FRotator(0.0, 15.0, 0.0).Quaternion();
	Host.ChildComp.SetRelativeRotation(Yaw90);
	Host.ChildComp.AddRelativeRotation(DeltaQuat);
	Host.ChildComp.AddLocalRotation(DeltaQuat);

	Host.ChildComp.SetComponentQuat(Yaw90);
	if (!Host.ChildComp.GetComponentQuat().Equals(Yaw90, 0.01))
	{
		Host.DestroyActor();
		return 6;
	}

	Host.ChildComp.SetWorldRotation(Yaw90);
	Host.ChildComp.SetWorldLocationAndRotation(FVector(5.0, 6.0, 7.0), Yaw90);
	Host.ChildComp.AddWorldRotation(DeltaQuat);

	FQuat SocketQuat = Host.ChildComp.GetSocketQuaternion(NAME_None);
	if (FMath::IsNaN(SocketQuat.W))
	{
		Host.DestroyActor();
		return 7;
	}

	Host.ChildComp.SetbVisualizeComponent(true);
	FBoxSphereBounds Bounds = Host.ChildComp.GetBounds();
	if (FMath::IsNaN(Bounds.SphereRadius))
	{
		Host.DestroyActor();
		return 8;
	}

	Host.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin component-library-attachment-hierarchy
 * @summary Verify USceneComponent::AttachToComponent, GetNumChildrenComponents, and IsAttachedTo overloads for component and actor targets.
 */
UCLASS()
class AComponentAttachmentActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent BaseRoot;
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AComponentAttachmentActor Host = Cast<AComponentAttachmentActor>(
		SpawnActor(AComponentAttachmentActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator));
	if (Host == nullptr || Host.BaseRoot == nullptr)
	{
		return 2;
	}

	USceneComponent DynamicChild = USceneComponent::Create(Host, FName("DynamicChild"));
	if (DynamicChild == nullptr)
	{
		Host.DestroyActor();
		return 3;
	}

	DynamicChild.AttachToComponent(Host.BaseRoot, NAME_None, EAttachmentRule::SnapToTarget);

	if (Host.BaseRoot.GetNumChildrenComponents() < 1)
	{
		Host.DestroyActor();
		return 4;
	}

	if (!DynamicChild.IsAttachedTo(Host.BaseRoot))
	{
		Host.DestroyActor();
		return 5;
	}

	if (!DynamicChild.IsAttachedTo(Host))
	{
		Host.DestroyActor();
		return 6;
	}

	Host.DestroyActor();
	return 0;
}
/** @end */
