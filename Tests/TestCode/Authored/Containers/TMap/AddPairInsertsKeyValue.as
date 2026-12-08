/**
 * @version v1
 * @summary Add inserts distinct keys and stores each value.
 * @topic Containers
 *
 * AddPairInsertsKeyValue
 */
/**
 * @begin AddPairInsertsKeyValue
 * @summary Add inserts distinct keys and stores each value.
 * @topic Containers
 */
bool AddPairInsertsKeyValue()
{
	TMap<FName, int32> Map;
	Map.Add(FName("Alpha"), 1);
	Map.Add(FName("Beta"), 2);
	return Map.Num() == 2 && Map[FName("Alpha")] == 1 && Map[FName("Beta")] == 2 && Map.Contains(FName("Beta"));
}
/** @end */
