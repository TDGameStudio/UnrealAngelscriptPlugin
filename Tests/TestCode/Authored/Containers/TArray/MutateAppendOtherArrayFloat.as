/**
 * @version v1
 * @summary An & TArray<float> receives Append of another array.
 * @topic Containers
 *
 * MutateAppendOtherArrayFloat
 */
/**
 * @begin MutateAppendOtherArrayFloat
 * @summary An & TArray<float> receives Append of another array.
 * @topic Containers
 */
void MutateAppendOtherArrayFloat(TArray<float>& Values)
{
	TArray<float> Other;
	Other.Add(20.0f);
	Other.Add(30.0f);
	Values.Append(Other);
}
/** @end */
