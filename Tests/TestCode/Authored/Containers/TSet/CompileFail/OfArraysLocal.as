/**
 * @summary Nested TSet<TArray<int>> as a local is rejected.
 * @topic Containers, TSet, GameTest, CompileFail
 */

/**
 * @begin OfArraysLocal
 * @summary Nested TSet<TArray<int>> as a local is rejected.
 */
void OfArraysLocal()
{
	TSet<TArray<int>> Groups;
}
/** @end */
