/**
 * @version v1
 * @summary FindOrAdd returns the existing value and ignores a later default.
 * @topic Containers
 *
 * FindOrAddReturnsExisting
 */
/**
 * @begin FindOrAddReturnsExisting
 * @summary FindOrAdd returns the existing value and ignores a later default.
 * @topic Containers
 */
bool FindOrAddReturnsExisting()
{
	TMap<FName, int32> Map;
	int32& WithDefault = Map.FindOrAdd(FName("Delta"), 9);
	int32& Existing = Map.FindOrAdd(FName("Delta"), 3);
	return WithDefault == 9 && Map[FName("Delta")] == 9 && Existing == 9;
}
/** @end */
