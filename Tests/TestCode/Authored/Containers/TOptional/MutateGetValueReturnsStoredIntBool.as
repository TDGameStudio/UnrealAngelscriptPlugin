/**
 * @version v1
 * @summary An & TOptional<bool> is rewritten through GetValue.
 * @topic Containers
 *
 * MutateGetValueReturnsStoredIntBool
 */
/**
 * @begin MutateGetValueReturnsStoredIntBool
 * @summary An & TOptional<bool> is rewritten through GetValue.
 * @topic Containers
 */
void MutateGetValueReturnsStoredIntBool(TOptional<bool>& Value)
{
	Value.GetValue() = false;
}
/** @end */
