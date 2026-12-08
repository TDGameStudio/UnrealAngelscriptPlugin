/**
 * @version v1
 * @summary A const& TOptional<FName> returns the stored value from GetValue.
 * @topic Containers
 *
 * ReadGetValueReturnsStoredIntFName
 */
/**
 * @begin ReadGetValueReturnsStoredIntFName
 * @summary A const& TOptional<FName> returns the stored value from GetValue.
 * @topic Containers
 */
bool ReadGetValueReturnsStoredIntFName(const TOptional<FName>& Value)
{
	return Value.GetValue() == FName("Red");
}
/** @end */
