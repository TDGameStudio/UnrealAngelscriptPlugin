/**
 * @summary FGenericPlatformMisc host API observes merged from Bindings leftovers.
 * @topic Unreal, CoreStructs, PlatformAndIO, GameTest
 */

/**
 * @begin request-exit
 * @summary Observe FGenericPlatformMisc request exit behavior.
 * @topic Deferred
 */
// Expected
// observations: RequestExit(false) returns to the caller. The
// boolean argument is consumed as the graceful rather than immediate path.
// Boundary/ownership: SubprocessOnly. SetupOwner=Runner. CleanupOwner=None.
// Immediate Force=true is not called. Missing allow-flag is setup failure.
bool ObserveRequestExitNominal(bool bAllowHostExit)
{
	if (!bAllowHostExit)
	{
		throw("TS_FGenericPlatformMisc_NamespaceAndGlobalFunctions_01 setup: RequestExit requires SubprocessOnly host");
	}
	FGenericPlatformMisc::RequestExit(false);
	return true;
}
/** @end */
