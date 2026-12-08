/**
 * @version v1
 * @summary Remove deletes a present FName key and returns false for a missing key.
 * @topic Containers
 *
 * RemoveKeyDropsPairFName
 */
/**
 * @begin RemoveKeyDropsPairFName
 * @summary Remove deletes a present FName key and returns false for a missing key.
 * @topic Containers
 */
bool RemoveKeyDropsPairFName()
{
	TMap<FName, int> Map;
	Map.Add(FName("Red"), 1);
	Map.Add(FName("Green"), 2);
	bool bRemoved = Map.Remove(FName("Red"));
	bool bMissing = Map.Remove(FName("Missing"));
	return bRemoved && !bMissing && Map.Num() == 1 && Map.Contains(FName("Green")) && !Map.Contains(FName("Red"));
}
/** @end */
