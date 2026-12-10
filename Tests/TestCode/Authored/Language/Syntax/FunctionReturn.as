/**
 * @summary Typed function returns including early and nested return.
 * @topic Language, Syntax, JIT
 */

/**
 * @begin function-return
 * @summary A function that returns a constant integer.
 * @topic RuntimeTest
 */
int Answer()
{
	return 42;
}
/** @end */

/**
 * @begin return-bool
 * @summary A function that returns a boolean literal.
 * @topic CoreTest
 */
bool Ready()
{
	return true;
}
/** @end */

/**
 * @begin return-float
 * @summary A function that returns a float literal.
 * @topic CoreTest
 */
float Scale()
{
	return 1.5f;
}
/** @end */

/**
 * @begin return-void-early
 * @summary A void function returns before later statements.
 * @topic CoreTest
 */
void EarlyExit(bool Flag)
{
	if (Flag)
	{
		return;
	}
	int Kept = 1;
}
/** @end */

/**
 * @begin return-string
 * @summary A function that returns a string literal.
 * @topic CoreTest
 */
string Message()
{
	return "ok";
}
/** @end */

/**
 * @begin return-from-nested-if
 * @summary A return inside a nested if leaves the function.
 * @topic CoreTest
 */
int NestedReturn(bool Outer, bool Inner)
{
	if (Outer)
	{
		if (Inner)
		{
			return 1;
		}
	}
	return 0;
}
/** @end */
