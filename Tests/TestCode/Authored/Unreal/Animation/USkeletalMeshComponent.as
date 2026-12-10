/**
 * @summary USkeletalMeshComponent host API observes merged from Bindings leftovers.
 * @topic Unreal, Animation, GameTest
 */

/**
 * @begin set-skeletal-mesh-asset
 * @summary Verify USkeletalMeshComponent set skeletal mesh asset behavior.
 * @topic Deferred
 */
bool ObserveSetSkeletalMeshAssetNominal(USkeletalMeshComponent Mesh, USkeletalMesh Asset)
{
	if (Mesh == nullptr)
	{
		throw("TS_USkeletalMeshComponent_MutationAndLifecycle_01 setup: required Mesh is null");
	}
	if (Asset == nullptr)
	{
		throw("TS_USkeletalMeshComponent_MutationAndLifecycle_01 setup: required Asset is null");
	}
	USkeletalMesh Original = Mesh.GetSkeletalMeshAsset();
	Mesh.SetSkeletalMeshAsset(Asset);
	USkeletalMesh First = Mesh.GetSkeletalMeshAsset();
	Mesh.SetSkeletalMeshAsset(Asset);
	USkeletalMesh Repeated = Mesh.GetSkeletalMeshAsset();
	Mesh.SetSkeletalMeshAsset(nullptr);
	USkeletalMesh Cleared = Mesh.GetSkeletalMeshAsset();
	Mesh.SetSkeletalMeshAsset(Original);
	return First == Asset && Repeated == Asset && Cleared == nullptr;
}
/** @end */

/**
 * @begin get-linked-anim-instances
 * @summary Observe USkeletalMeshComponent get linked anim instances behavior.
 * @topic Deferred
 */
// asset, and a follow-
// up Num() read on the returned array reference.
// Expected observations: GetLinkedAnimInstances returns a reference whose Num
// is stable across two reads. After SetSkeletalMeshAsset the getter returns
// that identity; nullptr clears it.
// Boundary/ownership: The linked-instance array aliases component storage.
// GetSkeletalMeshAsset does not transfer mesh ownership. SetupOwner=Runner.
bool ObserveGetLinkedAnimInstancesNominal(USkeletalMeshComponent Mesh)
{
	if (Mesh == nullptr)
	{
		throw("TS_USkeletalMeshComponent_Queries_01 setup: required Mesh is null");
	}
	const TArray<UAnimInstance>& Linked = Mesh.GetLinkedAnimInstances();
	int32 FirstNum = Linked.Num();
	const TArray<UAnimInstance>& Alias = Mesh.GetLinkedAnimInstances();
	int32 SecondNum = Alias.Num();
	return FirstNum == SecondNum;
}
/** @end */

/**
 * @begin get-skeletal-mesh-asset
 * @summary GetSkeletalMeshAsset does not transfer mesh ownership.
 * @topic Deferred
 */
// asset, and a follow-

bool ObserveGetSkeletalMeshAssetNominal(USkeletalMeshComponent Mesh, USkeletalMesh Asset)
{
	if (Mesh == nullptr)
	{
		throw("TS_USkeletalMeshComponent_Queries_01 setup: required Mesh is null");
	}
	if (Asset == nullptr)
	{
		throw("TS_USkeletalMeshComponent_Queries_01 setup: required Asset is null");
	}
	USkeletalMesh Original = Mesh.GetSkeletalMeshAsset();
	Mesh.SetSkeletalMeshAsset(Asset);
	USkeletalMesh Stored = Mesh.GetSkeletalMeshAsset();
	Mesh.SetSkeletalMeshAsset(nullptr);
	USkeletalMesh Cleared = Mesh.GetSkeletalMeshAsset();
	Mesh.SetSkeletalMeshAsset(Original);
	return Stored == Asset && Cleared == nullptr;
}
/** @end */
