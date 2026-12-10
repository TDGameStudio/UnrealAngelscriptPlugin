/**
 * @summary Mutating a TSet passed by value is rejected.
 * @topic Containers, TSet, GameTest, CompileFail
 */

/**
 * @begin ByValueMutation
 * @summary Mutating a TSet passed by value is rejected.
 */
int ByValueMutation(TSet<int> Values)
{
	Values.Add(1);
	return Values.Num();
}
/** @end */
