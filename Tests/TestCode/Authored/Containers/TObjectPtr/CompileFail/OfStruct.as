/**
 * @summary TObjectPtr of a struct is rejected: subtype must be a class type.
 * @topic Containers, TObjectPtr, GameHost, CompileFail
 */

/**
 * @begin OfStruct
 * @summary TObjectPtr of a struct is rejected: subtype must be a class type.
 */
void OfStruct()
{
	TObjectPtr<FVector> Ptr;
}
/** @end */
