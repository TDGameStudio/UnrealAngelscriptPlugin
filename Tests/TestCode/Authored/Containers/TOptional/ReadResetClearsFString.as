/**
 * @version v1
 * @summary A const& TOptional<FString> still reports set before Reset.
 * @topic Containers
 *
 * ReadResetClearsFString
 */
/**
 * @begin ReadResetClearsFString
 * @summary A const& TOptional<FString> still reports set before Reset.
 * @topic Containers
 */
bool ReadResetClearsFString(const TOptional<FString>& Value)
{
	return Value.IsSet() && Value.GetValue() == "alpha";
}
/** @end */
