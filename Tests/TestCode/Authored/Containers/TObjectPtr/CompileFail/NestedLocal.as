/**
 * @summary Nested TObjectPtr<TObjectPtr<UObject>> is rejected.
 * @topic Containers, TObjectPtr, GameTest, CompileFail
 */

/**
 * @begin NestedLocal
 * @summary Nested TObjectPtr<TObjectPtr<UObject>> is rejected.
 */
void NestedLocal()
{
	TObjectPtr<TObjectPtr<UObject>> Ptr;
}
/** @end */
