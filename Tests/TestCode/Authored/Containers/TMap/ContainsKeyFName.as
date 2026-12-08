/**
 * @version v1
 * @summary Contains is true for present FName keys after Add.
 * @topic Containers
 *
 * ContainsKeyFName
 */
/**
 * @begin ContainsKeyFName
 * @summary Contains is true for present FName keys after Add.
 * @topic Containers
 */
bool ContainsKeyFName()
{
	TMap<FName, int> Map;
	Map.Add(FName("Red"), 1);
	Map.Add(FName("Green"), 2);
	Map.Add(FName("Blue"), 3);
	return Map.Contains(FName("Red")) && Map.Contains(FName("Green")) && Map.Contains(FName("Blue"));
}
/** @end */
