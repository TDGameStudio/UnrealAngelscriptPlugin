/**
 * @version v1
 * @summary A const& TOptional<FString> reports IsSet after Set.
 * @topic Containers
 *
 * ReadIsSetAfterSetFString
 */
/**
 * @begin ReadIsSetAfterSetFString
 * @summary A const& TOptional<FString> reports IsSet after Set.
 * @topic Containers
 */
bool ReadIsSetAfterSetFString(const TOptional<FString>& Value)
{
	return Value.IsSet();
}
/** @end */
