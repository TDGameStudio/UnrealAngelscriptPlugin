/**
 * @summary Typed function returns including early and nested return.
 * @topic Language, Syntax, CoreHost, Positive, JIT
 */

/**
 * @begin function-return
 * @summary A function that returns a constant integer.
 */
int Answer()
{
	return 42;
}
/** @end */

/**
 * @begin return-bool
 * @summary A function that returns a boolean literal.
 */
bool Ready()
{
	return true;
}
/** @end */

/**
 * @begin return-float
 * @summary A function that returns a float literal.
 */
float Scale()
{
	return 1.5f;
}
/** @end */

/**
 * @begin return-void-early
 * @summary A void function returns before later statements.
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
 */
string Message()
{
	return "ok";
}
/** @end */

/**
 * @begin return-from-nested-if
 * @summary A return inside a nested if leaves the function.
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
