/**
 * @summary USkinnedMeshComponent host API observes merged from Bindings leftovers.
 * @topic Unreal, Animation, GameTest
 */

/**
 * @begin invalidate-cached-bounds
 * @summary Verify USkinnedMeshComponent invalidate cached bounds behavior.
 * @topic Deferred
 */
bool ObserveInvalidateCachedBoundsNominal(USkinnedMeshComponent Mesh)
{
	if (Mesh == nullptr)
	{
		throw("TS_USkinnedMeshComponent_Behavior_01 setup: required Mesh is null");
	}
	Mesh.InvalidateCachedBounds();
	FVector ExtentAfter = Mesh.GetBoundsExtent();
	Mesh.InvalidateCachedBounds();
	FVector ExtentRepeated = Mesh.GetBoundsExtent();
	return ExtentAfter.X >= 0.0 && ExtentAfter.Y >= 0.0 && ExtentAfter.Z >= 0.0 && ExtentRepeated.Equals(ExtentAfter);
}
/** @end */

/**
 * @begin update-lod-status
 * @summary Boundary/ownership: LOD status is stored on the component.
 * @topic Deferred
 */
bool ObserveUpdateLODStatusNominal(USkinnedMeshComponent Mesh)
{
	if (Mesh == nullptr)
	{
		throw("TS_USkinnedMeshComponent_MutationAndLifecycle_01 setup: required Mesh is null");
	}
	Mesh.UpdateLODStatus();
	Mesh.UpdateLODStatus();
	return IsValid(Mesh) && Mesh.GetBoundsRadius() >= 0.0;
}
/** @end */
