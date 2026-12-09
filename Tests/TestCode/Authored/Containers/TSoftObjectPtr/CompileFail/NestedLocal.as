/**
 * @summary TSoftObjectPtr<TSoftObjectPtr<UObject>> is rejected as a nested container.
 * @topic Containers, TSoftObjectPtr, GameHost, CompileFail
 */

/**
 * @begin NestedLocal
 * @summary TSoftObjectPtr<TSoftObjectPtr<UObject>> is rejected as a nested container.
 */
void NestedLocal()
{
	TSoftObjectPtr<TSoftObjectPtr<UObject>> Soft;
}
/** @end */
