/**
 * @summary Nested TSet<TSet<int>> as a return type is rejected.
 * @topic Containers, TSet, GameHost, CompileFail
 */

/**
 * @begin NestedReturn
 * @summary Nested TSet<TSet<int>> as a return type is rejected.
 */
TSet<TSet<int>> NestedReturn()
{
	TSet<TSet<int>> Values;
	return Values;
}
/** @end */
