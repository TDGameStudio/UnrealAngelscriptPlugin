/**
 * @summary TMap with an unknown value type is rejected.
 * @topic Containers, TMap, GameHost, CompileFail
 */

/**
 * @begin UnknownType
 * @summary TMap with an unknown value type is rejected.
 */
void UnknownType()
{
	TMap<int, NonExistent> Map;
}
/** @end */
