/**
 * @version v1
 * @summary An & TOptional<FName> is filled so Get returns the stored value.
 * @topic Containers
 *
 * FillByGetReturnsStoredValueFName
 */
/**
 * @begin FillByGetReturnsStoredValueFName
 * @summary An & TOptional<FName> is filled so Get returns the stored value.
 * @topic Containers
 */
void FillByGetReturnsStoredValueFName(TOptional<FName>& Result)
{
	Result.Set(FName("Red"));
}
/** @end */
