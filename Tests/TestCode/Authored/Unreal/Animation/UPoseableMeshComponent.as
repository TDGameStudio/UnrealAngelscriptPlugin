/**
 * @summary UPoseableMeshComponent host API observes merged from Bindings leftovers.
 * @topic Unreal, Animation, GameTest
 */

/**
 * @begin allocate-transform-data
 * @summary rebuilds component-space bones from that storage.
 * @topic Deferred
 */
bool ObserveAllocateTransformDataNominal(UPoseableMeshComponent Component)
{
	if (Component == nullptr)
	{
		throw("TS_UPoseableMeshComponent_Behavior_01 setup: required Component is null");
	}
	Component.AllocateTransformData();
	Component.AllocateTransformData();
	return IsValid(Component) && Component.GetBoundsRadius() >= 0.0;
}
/** @end */

/**
 * @begin refresh-bone-transforms
 * @summary rebuilds component-space bones from that storage.
 * @topic Deferred
 */
bool ObserveRefreshBoneTransformsNominal(UPoseableMeshComponent Component)
{
	if (Component == nullptr)
	{
		throw("TS_UPoseableMeshComponent_Behavior_01 setup: required Component is null");
	}
	Component.AllocateTransformData();
	Component.RefreshBoneTransforms();
	Component.RefreshBoneTransforms();
	return IsValid(Component) && Component.GetBoundsRadius() >= 0.0;
}
/** @end */
