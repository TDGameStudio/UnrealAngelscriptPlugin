/**
 * @summary Mutating a TMap passed by value is rejected.
 * @topic Containers, TMap, GameHost, CompileFail
 */

/**
 * @begin ByValueMutation
 * @summary Mutating a TMap passed by value is rejected.
 */
int ByValueMutation(TMap<int, FString> Map)
{
	Map.Add(1, "One");
	return Map.Num();
}
/** @end */
