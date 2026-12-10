/**
 * @summary FCpuProfilerTraceScoped host API observes merged from Bindings leftovers.
 * @topic Unreal, CoreStructs, PlatformAndIO, GameTest
 */

/**
 * @begin event
 * @summary the scope.
 */
bool ObserveEventNominal()
{
	int Sum = 0;
	{
		FCpuProfilerTraceScoped Event(FName("TestSource.CpuProfiler.Nominal"));
		for (int I = 0; I < 10; I++)
		{
			Sum += I;
		}
	}

	int EmptyScopeMarker = 0;
	{
		FCpuProfilerTraceScoped EmptyEvent(NAME_None);
		EmptyScopeMarker = 1;
	}
	return Sum == 45 && EmptyScopeMarker == 1;
}
/** @end */
