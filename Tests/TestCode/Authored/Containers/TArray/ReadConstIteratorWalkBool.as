/**
 * @version v1
 * @summary A const& TArray<bool> is walked with TArrayConstIterator.
 * @topic Containers
 *
 * ReadConstIteratorWalkBool
 */
/**
 * @begin ReadConstIteratorWalkBool
 * @summary A const& TArray<bool> is walked with TArrayConstIterator.
 * @topic Containers
 */
bool ReadConstIteratorWalkBool(const TArray<bool>& Values)
{
	TArrayConstIterator<bool> ConstIterator = Values.Iterator();
	const bool& First = ConstIterator.Proceed();
	const bool& Second = ConstIterator.Proceed();
	return First == false && Second == true && !ConstIterator.CanProceed;
}
/** @end */
