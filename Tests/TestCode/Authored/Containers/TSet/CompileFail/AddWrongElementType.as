/**
 * @summary Add with an element of the wrong type is rejected.
 * @topic Containers, TSet, GameTest, CompileFail
 */

/**
 * @begin AddWrongElementType
 * @summary Add with an element of the wrong type is rejected.
 */
void AddWrongElementType()
{
	TSet<int> Values;
	Values.Add("hello");
}
/** @end */
