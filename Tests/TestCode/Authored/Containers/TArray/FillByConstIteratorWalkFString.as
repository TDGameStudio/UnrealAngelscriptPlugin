/**
 * @version v1
 * @summary An & TArray<FString> is filled then walked with an iterator.
 * @topic Containers
 *
 * FillByConstIteratorWalkFString
 */
/**
 * @begin FillByConstIteratorWalkFString
 * @summary An & TArray<FString> is filled then walked with an iterator.
 * @topic Containers
 */
void FillByConstIteratorWalkFString(TArray<FString>& Result)
{
	Result.Add("alpha");
	Result.Add("beta");
	TArrayIterator<FString> Iterator = Result.Iterator();
	while (Iterator.CanProceed)
	{
		Iterator.Proceed();
	}
}
/** @end */
