/**
 * @version v1
 * @summary A const& TMap<FName, int> reports GetKeys membership without writing the map back.
 * @topic Containers
 *
 * ReadGetKeysListsPresentKeysFName
 */
/**
 * @begin ReadGetKeysListsPresentKeysFName
 * @summary A const& TMap<FName, int> reports GetKeys membership without writing the map back.
 * @topic Containers
 */
bool ReadGetKeysListsPresentKeysFName(const TMap<FName, int>& Values)
{
	TArray<FName> Keys;
	Values.GetKeys(Keys);
	return Keys.Num() == 3 && Keys.Contains(FName("Red")) && Keys.Contains(FName("Green")) && Keys.Contains(FName("Blue"));
}
/** @end */
