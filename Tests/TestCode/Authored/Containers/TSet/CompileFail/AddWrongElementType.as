/**
 * @summary Add with an element of the wrong type is rejected.
 * @topic Containers, TSet, GameHost, CompileFail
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
