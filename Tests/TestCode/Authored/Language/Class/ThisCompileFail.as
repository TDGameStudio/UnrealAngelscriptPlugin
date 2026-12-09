/**
 * @summary This forms that do not compile.
 * @topic Language, Class, CoreHost, CompileFail
 */

/**
 * @begin invalid-this-outside-class
 * @summary This has no referent at global scope.
 * @topic Negative
 */
void Test()
{
	int Value = this;
}
/** @end */
