/**
 * @summary TWeakObjectPtr of another TWeakObjectPtr is rejected as a nested container.
 * @topic Containers, TWeakObjectPtr, GameHost, CompileFail
 */

/**
 * @begin NestedLocal
 * @summary TWeakObjectPtr of another TWeakObjectPtr is rejected as a nested container.
 */
void NestedLocal()
{
	TWeakObjectPtr<TWeakObjectPtr<UObject>> Weak;
}
/** @end */
