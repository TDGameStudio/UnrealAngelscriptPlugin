/**
 * @summary TOptional with an unknown element type is rejected.
 * @topic Containers, TOptional, GameHost, CompileFail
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
