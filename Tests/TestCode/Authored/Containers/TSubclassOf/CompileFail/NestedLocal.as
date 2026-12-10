/**
 * @summary TSubclassOf<TSubclassOf<UObject>> is rejected as a nested container.
 * @topic Containers, TSubclassOf, GameTest, CompileFail
 */

/**
 * @begin NestedLocal
 * @summary TSubclassOf<TSubclassOf<UObject>> is rejected as a nested container.
 */
void NestedLocal()
{
	TSubclassOf<TSubclassOf<UObject>> Class;
}
/** @end */
