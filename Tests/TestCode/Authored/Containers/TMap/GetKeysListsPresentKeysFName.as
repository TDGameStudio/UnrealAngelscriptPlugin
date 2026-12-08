/**
 * @version v1
 * @summary GetKeys copies every FName key into the destination array.
 * @topic Containers
 *
 * GetKeysListsPresentKeysFName
 */
/**
 * @begin GetKeysListsPresentKeysFName
 * @summary GetKeys copies every FName key into the destination array.
 * @topic Containers
 */
bool GetKeysListsPresentKeysFName()
{
	TMap<FName, int> Map;
	Map.Add(FName("Red"), 1);
	Map.Add(FName("Green"), 2);
	TArray<FName> Keys;
	Map.GetKeys(Keys);
	return Keys.Num() == 2 && Keys.Contains(FName("Red")) && Keys.Contains(FName("Green"));
}
/** @end */
