/**
 * @summary Add with a key of the wrong type is rejected.
 * @topic Containers, TMap, GameTest, CompileFail
 */

/**
 * @begin AddWrongKeyType
 * @summary Add with a key of the wrong type is rejected.
 */
void AddWrongKeyType()
{
	TMap<FString, int> Map;
	Map.Add(42, 1);
}
/** @end */
