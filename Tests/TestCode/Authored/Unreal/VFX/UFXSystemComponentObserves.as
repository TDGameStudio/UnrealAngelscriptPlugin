/**
 * @summary UFXSystemComponent host API observes merged from Bindings leftovers.
 * @topic Unreal, VFX, GameHost, Positive
 */

/**
 * @begin deactivate-immediate
 * @summary SetupOwner=Runner.
 */
bool ObserveDeactivateImmediateNominal(UFXSystemComponent FXSystemComponent, AActor ExpectedOwner)
{
	if (FXSystemComponent == nullptr)
	{
		throw("TS_UFXSystemComponent_Behavior_01 setup: required FXSystemComponent is null");
	}
	FXSystemComponent.DeactivateImmediate();
	FXSystemComponent.DeactivateImmediate();
	return FXSystemComponent.GetOwner() == ExpectedOwner;
}
/** @end */
