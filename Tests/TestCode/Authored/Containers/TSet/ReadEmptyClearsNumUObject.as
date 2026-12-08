/**
 * @version v1
 * @summary A const& TSet<UObject> reports Empty as Num 0.
 * @topic Containers
 *
 * ReadEmptyClearsNumUObject
 */
/**
 * @begin ReadEmptyClearsNumUObject
 * @summary A const& TSet<UObject> reports Empty as Num 0.
 * @topic Containers
 */
bool ReadEmptyClearsNumUObject(const TSet<UObject>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}
/** @end */
