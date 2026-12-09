/**
 * @summary Method forms that do not compile.
 * @topic Language, Class, CoreHost, CompileFail
 */

/**
 * @begin invalid-unknown-method
 * @summary Calling a method that the class does not declare is rejected.
 * @topic Negative
 */
class AHolder
{
	int Value;
}

int Test()
{
	AHolder Object;
	return Object.Missing();
}
/** @end */
