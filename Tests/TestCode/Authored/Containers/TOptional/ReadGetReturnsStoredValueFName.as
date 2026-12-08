/**
 * @version v1
 * @summary A const& TOptional<FName> returns the stored value from Get.
 * @topic Containers
 *
 * ReadGetReturnsStoredValueFName
 */
/**
 * @begin ReadGetReturnsStoredValueFName
 * @summary A const& TOptional<FName> returns the stored value from Get.
 * @topic Containers
 */
bool ReadGetReturnsStoredValueFName(const TOptional<FName>& Value)
{
	return Value.Get(FName("Fallback")) == FName("Red");
}
/** @end */
