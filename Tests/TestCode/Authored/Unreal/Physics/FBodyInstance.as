/**
 * @summary FBodyInstance host API observes merged from Bindings leftovers.
 * @topic Unreal, Physics, GameTest
 */

/**
 * @begin weld
 * @summary physics typically report Weld false.
 */
bool ObserveWeldNominal()
{
	FBodyInstance Body;
	FBodyInstance TheirBody;
	FTransform TheirTM;
	bool bWelded = Body.Weld(TheirBody, TheirTM);
	FTransform Offset(FRotator::ZeroRotator, FVector(10.0, 0.0, 0.0), FVector::OneVector);
	bool bOffsetWelded = Body.Weld(TheirBody, Offset);
	return !bWelded && !bOffsetWelded;
}
/** @end */

/**
 * @begin un-weld
 * @summary physics typically report Weld false.
 */
bool ObserveUnWeldNominal()
{
	FBodyInstance Body;
	FBodyInstance TheirBody;
	FTransform TheirTM;
	bool bWelded = Body.Weld(TheirBody, TheirTM);
	Body.UnWeld(TheirBody);
	Body.UnWeld(TheirBody);
	return !bWelded;
}
/** @end */

/**
 * @begin set-use-ccd
 * @summary Observe FBodyInstance set use ccd behavior.
 */
// Expected
// observations: SetUseCCD(true) then SetUseCCD(false) complete on
// a default body that has no live physics handle. GetBodySetup stays null.
// Boundary/ownership: CCD is stored on this body instance. There is no live
// physics world required for the bind call.
bool ObserveSetUseCCDNominal()
{
	FBodyInstance Body;
	UBodySetup Before = Body.GetBodySetup();
	Body.SetUseCCD(true);
	Body.SetUseCCD(false);
	UBodySetup After = Body.GetBodySetup();
	return Before == nullptr && After == nullptr;
}
/** @end */

/**
 * @begin get-body-setup
 * @summary collision geometry asset is attached.
 * @topic Deferred
 */
bool ObserveGetBodySetupNominal(bool bExpectBoxSetup)
{
	FBodyInstance Body;
	UBodySetup DefaultSetup = Body.GetBodySetup();
	UBoxComponent BoxCdo = TSubclassOf<UBoxComponent>(UBoxComponent::StaticClass()).GetDefaultObject();
	if (BoxCdo == nullptr)
	{
		throw("TS_FBodyInstance_Queries_01 setup: required BoxCdo is null");
	}
	UBodySetup BoxSetup = BoxCdo.BodyInstance.GetBodySetup();
	if (bExpectBoxSetup)
	{
		return DefaultSetup == nullptr && BoxSetup != nullptr;
	}
	return DefaultSetup == nullptr && BoxSetup == nullptr;
}
/** @end */
