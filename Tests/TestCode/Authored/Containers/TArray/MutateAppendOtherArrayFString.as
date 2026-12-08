/**
 * @version v1
 * @summary An & TArray<FString> receives Append of another array.
 * @topic Containers
 *
 * MutateAppendOtherArrayFString
 */
/**
 * @begin MutateAppendOtherArrayFString
 * @summary An & TArray<FString> receives Append of another array.
 * @topic Containers
 */
void MutateAppendOtherArrayFString(TArray<FString>& Values)
{
	TArray<FString> Other;
	Other.Add("beta");
	Other.Add("gamma");
	Values.Append(Other);
}
/** @end */
