/**
 * @summary TArray of an undeclared element type is rejected.
 * @topic Containers, TArray, GameTest, CompileFail
 */

/**
 * @begin UnknownElementType
 * @summary TArray of an undeclared element type is rejected.
 */
void UnknownElementType()
{
	TArray<NonExistent> Arr;
}
/** @end */
