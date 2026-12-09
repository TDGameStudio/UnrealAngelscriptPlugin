/**
 * @summary Nested TObjectPtr<TObjectPtr<UObject>> is rejected.
 * @topic Containers, TObjectPtr, GameHost, CompileFail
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
