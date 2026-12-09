/**
 * @summary Compile-fail cases for DirectiveInString.
 * @topic Language, Preprocessor, CoreHost, CompileFail
 */

/**
 * @begin invalid-directive-outside-string
 * @summary A bare unknown directive token is not valid source.
 * @topic Negative, SourceOnly
 */
int Test()
{
#unknown
	return 1;
}
/** @end */

/**
 * @begin invalid-include-directive
 * @summary Include is not a supported source directive in this corpus.
 * @topic Negative, SourceOnly
 */
#include "Missing.as"
int Test()
{
	return 1;
}
/** @end */
