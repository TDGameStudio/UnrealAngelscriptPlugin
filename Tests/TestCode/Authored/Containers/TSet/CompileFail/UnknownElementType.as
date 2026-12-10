/**
 * @summary TSet with an unknown element type is rejected.
 * @topic Containers, TSet, GameTest, CompileFail
 */

/**
 * @begin UnknownElementType
 * @summary TSet with an unknown element type is rejected.
 */
void UnknownElementType()
{
	TSet<NonExistent> Values;
}
/** @end */
