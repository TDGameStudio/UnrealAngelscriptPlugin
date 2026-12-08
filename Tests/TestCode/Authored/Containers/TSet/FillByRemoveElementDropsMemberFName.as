/**
 * @version v1
 * @summary An & TSet<FName> is filled then Remove drops one member.
 * @topic Containers
 *
 * FillByRemoveElementDropsMemberFName
 */
/**
 * @begin FillByRemoveElementDropsMemberFName
 * @summary An & TSet<FName> is filled then Remove drops one member.
 * @topic Containers
 */
void FillByRemoveElementDropsMemberFName(TSet<FName>& Result)
{
	Result.Add(FName("Red"));
	Result.Add(FName("Green"));
	Result.Remove(FName("Red"));
}
/** @end */
