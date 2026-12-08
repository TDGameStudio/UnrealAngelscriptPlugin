/**
 * @version v1
 * @summary FindOrAdd returns the existing FName-key value and ignores a later default.
 * @topic Containers
 *
 * FindOrAddReturnsExistingFName
 */
/**
 * @begin FindOrAddReturnsExistingFName
 * @summary FindOrAdd returns the existing FName-key value and ignores a later default.
 * @topic Containers
 */
bool FindOrAddReturnsExistingFName()
{
	TMap<FName, int> Map;
	int& WithDefault = Map.FindOrAdd(FName("Delta"), 9);
	int& Existing = Map.FindOrAdd(FName("Delta"), 3);
	return WithDefault == 9 && Map[FName("Delta")] == 9 && Existing == 9;
}
/** @end */
