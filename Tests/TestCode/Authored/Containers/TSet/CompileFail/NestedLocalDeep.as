/**
 * @summary Nested TSet of TSet of TSet as a local is rejected.
 * @topic Containers, TSet, GameHost, CompileFail
 */

/**
 * @begin NestedLocalDeep
 * @summary Nested TSet of TSet of TSet as a local is rejected.
 */
void NestedLocalDeep()
{
	TSet<TSet<TSet<int>>> Nested;
}
/** @end */
