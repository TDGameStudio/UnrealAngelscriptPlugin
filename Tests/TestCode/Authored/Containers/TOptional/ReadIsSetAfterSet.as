/**
 * @version v1
 * @summary A const& TOptional<int32> reports IsSet after Set.
 * @topic Containers
 *
 * ReadIsSetAfterSet
 */
/**
 * @begin ReadIsSetAfterSet
 * @summary A const& TOptional<int32> reports IsSet after Set.
 * @topic Containers
 */
bool ReadIsSetAfterSet(const TOptional<int32>& Value)
{
	return Value.IsSet();
}
/** @end */
