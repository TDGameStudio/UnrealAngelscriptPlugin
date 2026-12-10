/**
 * @summary Compile-fail cases for DefiniteAssignment.
 * @topic Language, Operators, CoreTest, CompileFail
 */

/**
 * @begin invalid-unassigned-read
 * @summary Reading a local that is not definitely assigned is invalid.
 * @topic Negative, Deferred
 */
int Test(bool Flag)
{
	int X;
	if (Flag)
	{
		X = 1;
	}
	return X;
}
/** @end */
