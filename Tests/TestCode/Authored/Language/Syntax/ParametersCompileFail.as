/**
 * @summary Compile-fail cases for Parameters.
 * @topic Language, Syntax, CoreHost, CompileFail
 */

/**
 * @begin invalid-void-parameter
 * @summary Void is not a legal parameter type.
 * @topic Negative
 */
void Bad(void Amount)
{
}
/** @end */

/**
 * @begin invalid-function-unknown-parameter-type
 * @summary Compile-rejection form retained from legacy function unknown parameter type.
 * @topic Negative
 */
void Foo(NonExistentType X)
{
}
/** @end */

/**
 * @begin invalid-void-parameter-type
 * @summary Compile-rejection form retained from legacy void parameter type.
 * @topic Negative
 */
void Foo(void X)
{
}
/** @end */
