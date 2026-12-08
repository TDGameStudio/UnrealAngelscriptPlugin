/**
 * @version v1
 * @summary A const& TOptional<FName> reports the value stored by Set.
 * @topic Containers
 *
 * ReadSetValueFName
 */
/**
 * @begin ReadSetValueFName
 * @summary A const& TOptional<FName> reports the value stored by Set.
 * @topic Containers
 */
bool ReadSetValueFName(const TOptional<FName>& Value)
{
	return Value.IsSet() && Value.GetValue() == FName("Red");
}
/** @end */
