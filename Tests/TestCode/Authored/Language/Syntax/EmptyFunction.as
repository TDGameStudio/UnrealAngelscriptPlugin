/**
 * @summary Empty function bodies without observation wrappers.
 * @topic Language, Syntax, CoreHost, Positive, JIT
 */

/**
 * @begin empty-function
 * @summary An empty void function and an empty int function that still returns.
 */
void EmptyVoid()
{
}

int EmptyThenReturn()
{
	return 0;
}
/** @end */

/**
 * @begin empty-void-no-statements
 * @summary A void function whose body contains no statements.
 */
void Empty()
{
}
/** @end */

/**
 * @begin empty-inner-block
 * @summary A function whose only statement is an empty block.
 */
void EmptyBlock()
{
	{
	}
}
/** @end */

/**
 * @begin empty-void-trailing-comment
 * @summary An empty void function followed by a trailing comment.
 */
void EmptyTrailing()
{
} // trailing
/** @end */

/**
 * @begin empty-global-void
 * @summary An empty void function at global scope.
 */
void GlobalEmpty()
{
}
/** @end */
