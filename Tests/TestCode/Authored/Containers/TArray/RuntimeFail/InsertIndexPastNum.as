/**
 * @summary Insert past Num throws Need to insert between 0 and ArraySize.
 * @topic Containers, TArray, GameTest, RuntimeFail
 */

/**
 * @begin InsertIndexPastNum
 * @summary Insert past Num throws Need to insert between 0 and ArraySize.
 */
void InsertIndexPastNum()
{
	TArray<int32> Values;
	Values.Add(10);
	Values.Insert(9, 2);
}
/** @end */
