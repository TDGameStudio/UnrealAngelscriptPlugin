/**
 * @version v1
 * @summary An & TOptional<FName> is filled so GetValue can read it.
 * @topic Containers
 *
 * FillByGetValueReturnsStoredIntFName
 */
/**
 * @begin FillByGetValueReturnsStoredIntFName
 * @summary An & TOptional<FName> is filled so GetValue can read it.
 * @topic Containers
 */
void FillByGetValueReturnsStoredIntFName(TOptional<FName>& Result)
{
	Result.Set(FName("Red"));
}
/** @end */
