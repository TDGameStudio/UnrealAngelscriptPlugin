/**
 * @version v1
 * @summary A const& TOptional<bool> reports IsSet after Set.
 * @topic Containers
 *
 * ReadIsSetAfterSetBool
 */
/**
 * @begin ReadIsSetAfterSetBool
 * @summary A const& TOptional<bool> reports IsSet after Set.
 * @topic Containers
 */
bool ReadIsSetAfterSetBool(const TOptional<bool>& Value)
{
	return Value.IsSet();
}
/** @end */
