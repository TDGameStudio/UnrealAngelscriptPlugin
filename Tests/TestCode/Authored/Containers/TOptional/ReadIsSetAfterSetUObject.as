/**
 * @version v1
 * @summary A const& TOptional<UObject> reports IsSet after Set.
 * @topic Containers
 *
 * ReadIsSetAfterSetUObject
 */
/**
 * @begin ReadIsSetAfterSetUObject
 * @summary A const& TOptional<UObject> reports IsSet after Set.
 * @topic Containers
 */
bool ReadIsSetAfterSetUObject(const TOptional<UObject>& Value)
{
	return Value.IsSet();
}
/** @end */
