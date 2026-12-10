/**
 * @summary Add with a value of the wrong type is rejected.
 * @topic Containers, TMap, GameTest, CompileFail
 */

/**
 * @begin AddWrongValueType
 * @summary Add with a value of the wrong type is rejected.
 */
void AddWrongValueType()
{
	TMap<FString, int> Map;
	Map.Add("key", "value");
}
/** @end */
