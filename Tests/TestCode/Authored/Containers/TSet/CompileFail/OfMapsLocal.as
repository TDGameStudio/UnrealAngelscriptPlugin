/**
 * @summary Nested TSet<TMap<int, int>> as a local is rejected.
 * @topic Containers, TSet, GameHost, CompileFail
 */

/**
 * @begin OfMapsLocal
 * @summary Nested TSet<TMap<int, int>> as a local is rejected.
 */
void OfMapsLocal()
{
	TSet<TMap<int, int>> Groups;
}
/** @end */
