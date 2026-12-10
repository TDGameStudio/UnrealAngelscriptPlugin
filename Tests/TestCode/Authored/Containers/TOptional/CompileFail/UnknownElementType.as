/**
 * @summary TOptional with an unknown element type is rejected.
 * @topic Containers, TOptional, GameTest, CompileFail
 */

/**
 * @begin UnknownElementType
 * @summary TOptional with an unknown element type is rejected.
 */
void UnknownElementType()
{
	TOptional<FNotAType> Optional;
}
/** @end */
