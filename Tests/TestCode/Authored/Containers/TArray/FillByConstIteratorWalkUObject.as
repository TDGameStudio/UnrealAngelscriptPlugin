/**
 * @version v1
 * @summary An & TArray<UObject> is filled then walked with an iterator.
 * @topic Containers
 *
 * FillByConstIteratorWalkUObject
 */
/**
 * @begin FillByConstIteratorWalkUObject
 * @summary An & TArray<UObject> is filled then walked with an iterator.
 * @topic Containers
 */
UCLASS()
class UTArrayFillByConstIteratorWalkUObjectHost : UObject
{
}

void FillByConstIteratorWalkUObject(TArray<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillByConstIteratorWalkUObjectHost::StaticClass(), FName("FillByConstIteratorWalk_0"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillByConstIteratorWalkUObjectHost::StaticClass(), FName("FillByConstIteratorWalk_1"), true));
	TArrayIterator<UObject> Iterator = Result.Iterator();
	while (Iterator.CanProceed)
	{
		Iterator.Proceed();
	}
}
/** @end */
