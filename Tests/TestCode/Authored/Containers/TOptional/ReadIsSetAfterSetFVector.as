/**
 * @version v1
 * @summary A const& TOptional<FVector> reports IsSet after Set.
 * @topic Containers
 *
 * ReadIsSetAfterSetFVector
 */
/**
 * @begin ReadIsSetAfterSetFVector
 * @summary A const& TOptional<FVector> reports IsSet after Set.
 * @topic Containers
 */
bool ReadIsSetAfterSetFVector(const TOptional<FVector>& Value)
{
	return Value.IsSet();
}
/** @end */
