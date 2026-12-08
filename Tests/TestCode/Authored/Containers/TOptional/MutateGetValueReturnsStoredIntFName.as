/**
 * @version v1
 * @summary An & TOptional<FName> is rewritten through GetValue.
 * @topic Containers
 *
 * MutateGetValueReturnsStoredIntFName
 */
/**
 * @begin MutateGetValueReturnsStoredIntFName
 * @summary An & TOptional<FName> is rewritten through GetValue.
 * @topic Containers
 */
void MutateGetValueReturnsStoredIntFName(TOptional<FName>& Value)
{
	Value.GetValue() = FName("Green");
}
/** @end */
