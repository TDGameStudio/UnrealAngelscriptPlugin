/**
 * @version v1
 * @summary An & TMap<FName, int> is filled so GetKeys can list present keys.
 * @topic Containers
 *
 * FillByGetKeysListsPresentKeysFName
 */
/**
 * @begin FillByGetKeysListsPresentKeysFName
 * @summary An & TMap<FName, int> is filled so GetKeys can list present keys.
 * @topic Containers
 */
void FillByGetKeysListsPresentKeysFName(TMap<FName, int>& Result)
{
	Result.Add(FName("Red"), 1);
	Result.Add(FName("Green"), 2);
	Result.Add(FName("Blue"), 3);
}
/** @end */
