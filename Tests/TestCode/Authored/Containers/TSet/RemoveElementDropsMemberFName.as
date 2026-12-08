/**
 * @version v1
 * @summary Remove of a present FName member returns true and drops that member.
 * @topic Containers
 *
 * RemoveElementDropsMemberFName
 */
/**
 * @begin RemoveElementDropsMemberFName
 * @summary Remove of a present FName member returns true and drops that member.
 * @topic Containers
 */
bool RemoveElementDropsMemberFName()
{
	TSet<FName> Values;
	Values.Add(FName("Red"));
	Values.Add(FName("Green"));
	bool bRemoved = Values.Remove(FName("Red"));
	return bRemoved && Values.Num() == 1 && Values.Contains(FName("Green")) && !Values.Contains(FName("Red"));
}
/** @end */
