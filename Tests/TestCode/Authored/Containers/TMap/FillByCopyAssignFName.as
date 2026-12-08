/**
 * @version v1
 * @summary An & TMap<FName, int> is filled by assigning a local source map.
 * @topic Containers
 *
 * FillByCopyAssignFName
 */
/**
 * @begin FillByCopyAssignFName
 * @summary An & TMap<FName, int> is filled by assigning a local source map.
 * @topic Containers
 */
void FillByCopyAssignFName(TMap<FName, int>& Result)
{
	TMap<FName, int> Source;
	Source.Add(FName("Red"), 1);
	Source.Add(FName("Green"), 2);
	Source.Add(FName("Blue"), 3);
	Result = Source;
}
/** @end */
