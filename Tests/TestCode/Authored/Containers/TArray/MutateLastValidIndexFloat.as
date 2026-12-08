/**
 * @version v1
 * @summary An & TArray<float> overwrites Last() in place.
 * @topic Containers
 *
 * MutateLastValidIndexFloat
 */
/**
 * @begin MutateLastValidIndexFloat
 * @summary An & TArray<float> overwrites Last() in place.
 * @topic Containers
 */
void MutateLastValidIndexFloat(TArray<float>& Values)
{
	Values.Last() = 99.0f;
}
/** @end */
