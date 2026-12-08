/**
 * @version v1
 * @summary An & TOptional<int32> is rewritten through GetValue.
 * @topic Containers
 *
 * MutateGetValueReturnsStoredInt
 */
/**
 * @begin MutateGetValueReturnsStoredInt
 * @summary An & TOptional<int32> is rewritten through GetValue.
 * @topic Containers
 */
void MutateGetValueReturnsStoredInt(TOptional<int32>& Value)
{
	Value.GetValue() = 11;
}
/** @end */
