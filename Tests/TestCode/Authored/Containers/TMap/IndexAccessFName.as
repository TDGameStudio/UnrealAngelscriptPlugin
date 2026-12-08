/**
 * @version v1
 * @summary Bracket access reads and writes an existing FName key.
 * @topic Containers
 *
 * IndexAccessFName
 */
/**
 * @begin IndexAccessFName
 * @summary Bracket access reads and writes an existing FName key.
 * @topic Containers
 */
bool IndexAccessFName()
{
	TMap<FName, int> Map;
	Map.Add(FName("Red"), 1);
	if (Map[FName("Red")] != 1)
	{
		return false;
	}

	Map[FName("Red")] = 9;
	return Map[FName("Red")] == 9 && Map.Num() == 1;
}
/** @end */
