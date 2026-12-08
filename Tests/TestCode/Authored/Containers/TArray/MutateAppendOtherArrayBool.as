/**
 * @version v1
 * @summary An & TArray<bool> receives Append of another array.
 * @topic Containers
 *
 * MutateAppendOtherArrayBool
 */
/**
 * @begin MutateAppendOtherArrayBool
 * @summary An & TArray<bool> receives Append of another array.
 * @topic Containers
 */
void MutateAppendOtherArrayBool(TArray<bool>& Values)
{
	TArray<bool> Other;
	Other.Add(true);
	Other.Add(false);
	Values.Append(Other);
}
/** @end */
