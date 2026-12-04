/**
 * @version v1
 * @summary Unsupported anonymous lambda syntax is rejected at compile time.
 * @topic Language
 * @topic Callable
 * @topic CompileFail
 *
 * LambdaSyntaxCompileFail // Unsupported anonymous lambda syntax is rejected at compile time.
 * LambdaSyntaxCompileFail_variant // Variant check: Unsupported anonymous lambda syntax is rejected at compile time.
 */
/**
 * @begin LambdaSyntaxCompileFail
 * @summary Unsupported anonymous lambda syntax is rejected at compile time.
 * @topic Language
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
 * @topic Language
 */
// Variant for LambdaSyntaxCompileFail
int32 RunLambda()
{
	auto Fn = function(int32 X) { return X + 1; };
	return 0;
}
/** @end */
