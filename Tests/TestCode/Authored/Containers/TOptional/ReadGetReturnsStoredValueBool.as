/**
 * @version v1
 * @summary A const& TOptional<bool> returns the stored value from Get.
 * @topic Containers
 *
 * ReadGetReturnsStoredValueBool
 */
/**
 * @begin ReadGetReturnsStoredValueBool
 * @summary A const& TOptional<bool> returns the stored value from Get.
 * @topic Containers
 */
bool ReadGetReturnsStoredValueBool(const TOptional<bool>& Value)
{
	return Value.Get(false) == true;
}
/** @end */
