/**
 * @summary UPackage host API observes merged from Bindings leftovers.
 * @topic Unreal, CoreUObject, GameTest
 */

/**
 * @begin is-dirty
 * @summary is borrowed from the engine.
 * @topic Deferred
 */
bool ObserveIsDirtyNominal(UPackage Package, UObject Marker)
{
	if (Package == nullptr)
	{
		throw("TS_UPackage_Queries_01 setup: required Package is null");
	}
	if (Marker == nullptr)
	{
		throw("TS_UPackage_Queries_01 setup: required Marker is null");
	}
	Marker.MarkPackageDirty();
	bool bAfterDirty = Package.IsDirty();
	bool bRepeat = Package.IsDirty();
	return bAfterDirty && bRepeat == bAfterDirty;
}
/** @end */
