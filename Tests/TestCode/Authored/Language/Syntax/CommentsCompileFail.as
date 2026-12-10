/**
 * @summary Compile-fail cases for Comments.
 * @topic Language, Syntax, CoreTest, CompileFail
 */

/**
 * @begin invalid-unterminated-block-comment
 * @summary A block comment must close.
 * @topic Negative
 */
int Test()
{
	/* unterminated
	return 1;
}
/** @end */
