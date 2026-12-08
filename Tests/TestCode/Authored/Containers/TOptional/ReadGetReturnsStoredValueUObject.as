/**
 * @version v1
 * @summary A const& TOptional<UObject> returns the stored handle from Get.
 * @topic Containers
 *
 * ReadGetReturnsStoredValueUObject
 */
/**
 * @begin ReadGetReturnsStoredValueUObject
 * @summary A const& TOptional<UObject> returns the stored handle from Get.
 * @topic Containers
 */
bool ReadGetReturnsStoredValueUObject(const TOptional<UObject>& Value)
{
	return Value.Get(nullptr) != nullptr;
}
/** @end */
