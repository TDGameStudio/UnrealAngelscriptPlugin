/**
 * @summary Assigning a value of the wrong element type onto TOptional<int32> is rejected.
 * @topic Containers, TOptional, GameTest, CompileFail
 */

/**
 * @begin AssignWrongElementType
 * @summary Assigning a value of the wrong element type onto TOptional<int32> is rejected.
 */
void AssignWrongElementType()
{
	TOptional<int32> Optional;
	Optional = "hello";
}
/** @end */
