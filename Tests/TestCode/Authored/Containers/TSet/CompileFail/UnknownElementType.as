/**
 * @summary TSet with an unknown element type is rejected.
 * @topic Containers, TSet, GameHost, CompileFail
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
