/**
 * @version v1
 * @summary A const& TOptional<bool> returns the stored value from GetValue.
 * @topic Containers
 *
 * ReadGetValueReturnsStoredIntBool
 */
/**
 * @begin ReadGetValueReturnsStoredIntBool
 * @summary A const& TOptional<bool> returns the stored value from GetValue.
 * @topic Containers
 */
bool ReadGetValueReturnsStoredIntBool(const TOptional<bool>& Value)
{
	return Value.GetValue() == true;
}
/** @end */
