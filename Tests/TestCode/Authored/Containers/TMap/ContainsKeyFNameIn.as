/**
 * @version v1
 * @summary Contains on a const TMap<FName,int>& reads present keys without writing the map back.
 * @topic Containers
 *
 * ContainsKeyFNameIn
 */
/**
 * @begin ContainsKeyFNameIn
 * @summary Contains on a const TMap<FName,int>& reads present keys without writing the map back.
 * @topic Containers
 */
bool ContainsKeyFNameIn(const TMap<FName, int>& Values)
{
	return Values.Contains(FName("Red")) && Values.Contains(FName("Green")) && Values.Contains(FName("Blue"));
}
/** @end */
