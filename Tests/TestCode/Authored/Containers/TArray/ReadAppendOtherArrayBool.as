/**
 * @version v1
 * @summary A const& TArray<bool> reports Append order.
 * @topic Containers
 *
 * ReadAppendOtherArrayBool
 */
/**
 * @begin ReadAppendOtherArrayBool
 * @summary A const& TArray<bool> reports Append order.
 * @topic Containers
 */
bool ReadAppendOtherArrayBool(const TArray<bool>& Values)
{
	return Values.Num() == 3 && Values[0] == false && Values[1] == true && Values[2] == false;
}
/** @end */
