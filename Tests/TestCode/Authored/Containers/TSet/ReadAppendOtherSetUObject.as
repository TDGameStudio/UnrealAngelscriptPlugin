/**
 * @version v1
 * @summary A const& TSet<UObject> reports Append membership by identity.
 * @topic Containers
 *
 * ReadAppendOtherSetUObject
 */
/**
 * @begin ReadAppendOtherSetUObject
 * @summary A const& TSet<UObject> reports Append membership by identity.
 * @topic Containers
 */
bool ReadAppendOtherSetUObject(const TSet<UObject>& Values)
{
	int32 Count = 0;
	for (UObject Item : Values)
	{
		if (Item == nullptr || !Values.Contains(Item))
		{
			return false;
		}
		Count += 1;
	}
	return Values.Num() == 3 && Count == 3;
}
/** @end */
