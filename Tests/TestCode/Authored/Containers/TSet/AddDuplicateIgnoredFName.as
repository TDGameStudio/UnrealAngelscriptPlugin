/**
 * @version v1
 * @summary A duplicate FName Add is ignored and is not appended.
 * @topic Containers
 *
 * AddDuplicateIgnoredFName
 */
/**
 * @begin AddDuplicateIgnoredFName
 * @summary A duplicate FName Add is ignored and is not appended.
 * @topic Containers
 */
bool AddDuplicateIgnoredFName()
{
	TSet<FName> Values;
	Values.Add(FName("Red"));
	if (Values.Num() != 1 || !Values.Contains(FName("Red")))
	{
		return false;
	}

	Values.Add(FName("Red"));
	return Values.Num() == 1 && Values.Contains(FName("Red"));
}
/** @end */
