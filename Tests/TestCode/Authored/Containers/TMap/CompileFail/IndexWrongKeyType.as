/**
 * @summary Bracket access with a key of the wrong type is rejected.
 * @topic Containers, TMap, GameHost, CompileFail
 */

/**
 * @begin IndexWrongKeyType
 * @summary Bracket access with a key of the wrong type is rejected.
 */
void IndexWrongKeyType()
{
	TMap<FString, int> Map;
	int X = Map[42];
}
/** @end */
