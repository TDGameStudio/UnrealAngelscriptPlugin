/**
 * @version v1
 * @summary A const& TOptional<FName> still reports set before Reset.
 * @topic Containers
 *
 * ReadResetClearsFName
 */
/**
 * @begin ReadResetClearsFName
 * @summary A const& TOptional<FName> still reports set before Reset.
 * @topic Containers
 */
bool ReadResetClearsFName(const TOptional<FName>& Value)
{
	return Value.IsSet() && Value.GetValue() == FName("Red");
}
/** @end */
