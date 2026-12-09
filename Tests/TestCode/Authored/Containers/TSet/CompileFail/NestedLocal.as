/**
 * @summary Nested TSet<TSet<int>> as a local is rejected.
 * @topic Containers, TSet, GameHost, CompileFail
 */

/**
 * @begin NestedLocal
 * @summary Nested TSet<TSet<int>> as a local is rejected.
 */
void NestedLocal()
{
	TSet<TSet<int>> Nested;
}
/** @end */
