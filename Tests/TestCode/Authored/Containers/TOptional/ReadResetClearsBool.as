/**
 * @version v1
 * @summary A const& TOptional<bool> still reports set before Reset.
 * @topic Containers
 *
 * ReadResetClearsBool
 */
/**
 * @begin ReadResetClearsBool
 * @summary A const& TOptional<bool> still reports set before Reset.
 * @topic Containers
 */
bool ReadResetClearsBool(const TOptional<bool>& Value)
{
	return Value.IsSet() && Value.GetValue() == true;
}
/** @end */
