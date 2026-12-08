/**
 * @version v1
 * @summary A const& TArray<float> reports assigned element order.
 * @topic Containers
 *
 * ReadCopyAssignFloat
 */
/**
 * @begin ReadCopyAssignFloat
 * @summary A const& TArray<float> reports assigned element order.
 * @topic Containers
 */
bool ReadCopyAssignFloat(const TArray<float>& Values)
{
	return Values.Num() == 2 && Values[0] == 1.0f && Values[1] == 2.0f;
}
/** @end */
