/**
 * @summary Add of FString into TArray<int> is rejected.
 * @topic Containers, TArray, GameTest, CompileFail
 */

/**
 * @begin AddWrongElementType
 * @summary Add of FString into TArray<int> is rejected.
 */
void AddWrongElementType()
{
	TArray<int> Arr;
	Arr.Add("hello");
}
/** @end */
