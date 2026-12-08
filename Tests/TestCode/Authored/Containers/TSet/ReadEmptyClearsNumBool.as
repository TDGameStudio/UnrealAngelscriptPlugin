/**
 * @version v1
 * @summary A const& TSet<bool> reports Empty as Num 0.
 * @topic Containers
 *
 * ReadEmptyClearsNumBool
 */
/**
 * @begin ReadEmptyClearsNumBool
 * @summary A const& TSet<bool> reports Empty as Num 0.
 * @topic Containers
 */
bool ReadEmptyClearsNumBool(const TSet<bool>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}
/** @end */
