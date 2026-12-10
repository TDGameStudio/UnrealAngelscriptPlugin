/**
 * @summary Compile-fail cases for FunctionModifiers.
 * @topic Language, Syntax, CoreTest, CompileFail
 */

/**
 * @begin invalid-local-on-class-method
 * @summary The local prefix is not valid on a class method.
 * @topic Negative, Deferred
 */
class AItem
{
	local int Read()
	{
		return 1;
	}
}
/** @end */

/**
 * @begin invalid-access-at-global-scope
 * @summary An access policy declaration is rejected outside a record.
 * @topic Negative
 */
access Friends = private;
/** @end */
