/**
 * @version v1
 * @summary Bracket access on a const TMap<FName,int>& reads stored values without writing the map back.
 * @topic Containers
 *
 * IndexAccessFNameIn
 */
/**
 * @begin IndexAccessFNameIn
 * @summary Bracket access on a const TMap<FName,int>& reads stored values without writing the map back.
 * @topic Containers
 */
bool IndexAccessFNameIn(const TMap<FName, int>& Values)
{
	return Values.Num() == 3
		&& Values[FName("Red")] == 1
		&& Values[FName("Green")] == 2
		&& Values[FName("Blue")] == 3;
}
/** @end */
