/**
 * @version v1
 * @summary Add inserts distinct FName keys and stores each value.
 * @topic Containers
 *
 * AddPairInsertsKeyValueFName
 */
/**
 * @begin AddPairInsertsKeyValueFName
 * @summary Add inserts distinct FName keys and stores each value.
 * @topic Containers
 */
bool AddPairInsertsKeyValueFName()
{
	TMap<FName, int> Map;
	Map.Add(FName("Red"), 1);
	Map.Add(FName("Green"), 2);
	return Map.Num() == 2 && Map[FName("Red")] == 1 && Map[FName("Green")] == 2 && Map.Contains(FName("Green"));
}
/** @end */
