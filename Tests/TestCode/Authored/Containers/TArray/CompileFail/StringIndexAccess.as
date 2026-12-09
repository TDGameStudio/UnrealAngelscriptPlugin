/**
 * @summary String index on TArray is rejected.
 * @topic Containers, TArray, GameHost, CompileFail
 */

/**
 * @begin StringIndexAccess
 * @summary String index on TArray is rejected.
 */
void StringIndexAccess()
{
	TArray<int> Arr;
	Arr.Add(1);
	int X = Arr["key"];
}
/** @end */
