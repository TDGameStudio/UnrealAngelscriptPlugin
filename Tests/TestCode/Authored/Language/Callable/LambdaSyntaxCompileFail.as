/**
 * @summary Unsupported anonymous lambda syntax is rejected at compile time.
 * @topic Language, Callable, CoreHost, CompileFail
 */

/**
 * @begin LambdaSyntaxCompileFail
 * @summary Unsupported anonymous lambda syntax is rejected at compile time.
 */
int32 RunLambda()
{
	auto Fn = function(int32 X) { return X + 1; };
	return 0;
}
/** @end */

/**
 * @begin LambdaSyntaxCompileFail_variant
 * @summary Variant check: Unsupported anonymous lambda syntax is rejected at compile time.
 */
// Variant for LambdaSyntaxCompileFail
int32 RunLambda()
{
	auto Fn = function(int32 X) { return X + 1; };
	return 0;
}
/** @end */
