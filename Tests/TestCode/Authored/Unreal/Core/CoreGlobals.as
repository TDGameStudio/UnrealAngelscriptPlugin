/**
 * @summary CoreGlobals host API observes merged from Bindings leftovers.
 * @topic Unreal, CoreStructs, PlatformAndIO, GameTest
 */

/**
 * @begin is-running-cook-commandlet
 * @summary Verify CoreGlobals is running cook commandlet behavior.
 */
//

bool ObserveIsRunningCookCommandletNominal(bool bExpectCookCommandlet)
{
	bool bCooking = IsRunningCookCommandlet();
	bool bImpliesCommandlet = !bCooking || IsRunningCommandlet();
	return bCooking == bExpectCookCommandlet && bImpliesCommandlet;
}
/** @end */

/**
 * @begin is-running-dlc-cook-commandlet
 * @summary Verify CoreGlobals is running dlc cook commandlet behavior.
 */
//

bool ObserveIsRunningDLCCookCommandletNominal(bool bExpectDlcCookCommandlet)
{
	bool bDlcCook = IsRunningDLCCookCommandlet();
	bool bImpliesCook = !bDlcCook || IsRunningCookCommandlet();
	return bDlcCook == bExpectDlcCookCommandlet && bImpliesCook;
}
/** @end */

/**
 * @begin get-running-commandlet-class
 * @summary Verify CoreGlobals get running commandlet class behavior.
 */
//

bool ObserveGetRunningCommandletClassNominal(bool bExpectCommandlet)
{
	UClass CommandletClass = GetRunningCommandletClass();
	if (bExpectCommandlet)
	{
		return IsRunningCommandlet() && CommandletClass != nullptr;
	}
	return !IsRunningCommandlet() && CommandletClass == nullptr;
}
/** @end */
