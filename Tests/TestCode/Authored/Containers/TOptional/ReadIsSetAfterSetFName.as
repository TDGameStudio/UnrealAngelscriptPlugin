/**
 * @version v1
 * @summary A const& TOptional<FName> reports IsSet after Set.
 * @topic Containers
 *
 * ReadIsSetAfterSetFName
 */
/**
 * @begin ReadIsSetAfterSetFName
 * @summary A const& TOptional<FName> reports IsSet after Set.
 * @topic Containers
 */
bool ReadIsSetAfterSetFName(const TOptional<FName>& Value)
{
	return Value.IsSet();
}
/** @end */
