/**
 * @version v1
 * @summary Remove deletes a present key and returns false for a missing key.
 * @topic Containers
 *
 * RemoveKeyDropsPair
 */
/**
 * @begin RemoveKeyDropsPair
 * @summary Remove deletes a present key and returns false for a missing key.
 * @topic Containers
 */
bool RemoveKeyDropsPair()
{
	TMap<FName, int32> Map;
	Map.Add(FName("Alpha"), 1);
	Map.Add(FName("Beta"), 2);
	bool bRemoved = Map.Remove(FName("Alpha"));
	bool bMissing = Map.Remove(FName("Gamma"));
	return bRemoved && !bMissing && Map.Num() == 1 && Map.Contains(FName("Beta")) && !Map.Contains(FName("Alpha"));
}
/** @end */
