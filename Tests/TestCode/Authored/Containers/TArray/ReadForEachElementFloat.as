/**
 * @version v1
 * @summary A const& TArray<float> is summed by range-for.
 * @topic Containers
 *
 * ReadForEachElementFloat
 */
/**
 * @begin ReadForEachElementFloat
 * @summary A const& TArray<float> is summed by range-for.
 * @topic Containers
 */
bool ReadForEachElementFloat(const TArray<float>& Values)
{
	float Sum = 0.0f;
	for (const float& Value : Values)
	{
		Sum += Value;
	}
	return Sum == 60.0f;
}
/** @end */
