/**
 * @summary Assigning TArray<FString> onto TArray<int> is rejected.
 * @topic Containers, TArray, GameHost, CompileFail
 */

/**
 * @begin AssignWrongElementType
 * @summary Assigning TArray<FString> onto TArray<int> is rejected.
 */
void AssignWrongElementType()
{
	TArray<int> A;
	TArray<FString> B;
	A = B;
}
/** @end */
