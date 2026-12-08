/**
 * @version v1
 * @summary Add of the same FName key twice keeps Num and stores the last value.
 * @topic Containers
 *
 * AddOverwriteReplacesValueFName
 */
/**
 * @begin AddOverwriteReplacesValueFName
 * @summary Add of the same FName key twice keeps Num and stores the last value.
 * @topic Containers
 */
bool AddOverwriteReplacesValueFName()
{
	TMap<FName, int> Map;
	Map.Add(FName("Red"), 1);
	if (Map.Num() != 1 || Map[FName("Red")] != 1)
	{
		return false;
	}

	Map.Add(FName("Red"), 9);
	return Map.Num() == 1 && Map.Contains(FName("Red")) && Map[FName("Red")] == 9;
}
/** @end */
