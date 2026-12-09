/**
 * @summary String text that looks like a directive but is only source characters.
 * @topic Language, Preprocessor, CoreHost, Positive, JIT
 */

/**
 * @begin directive-in-string
 * @summary A string literal contains #if text that is not a directive.
 * @topic SourceOnly
 */
int CountLiteral()
{
	string Text = "#if 0 this is not a directive";
	return Text.length();
}
/** @end */

/**
 * @begin elif-in-string
 * @summary Elif text inside quotes remains a string payload.
 * @topic SourceOnly
 */
int ElifLiteral()
{
	string Text = "#elif NEVER";
	return Text.length();
}
/** @end */

/**
 * @begin endif-in-string
 * @summary Endif text inside quotes is not a directive.
 * @topic SourceOnly
 */
int Count()
{
	string Text = "#endif";
	return Text.length();
}
/** @end */

/**
 * @begin if-in-line-comment
 * @summary A line comment may contain #if text.
 * @topic SourceOnly
 */
int Count()
{
	// #if 0 this is a comment
	return 1;
}
/** @end */

/**
 * @begin if-in-block-comment
 * @summary A block comment may contain #endif text.
 * @topic SourceOnly
 */
int Count()
{
	/* #endif */
	return 1;
}
/** @end */

/**
 * @begin define-looking-string
 * @summary Define text inside quotes remains a string payload.
 * @topic SourceOnly
 */
int DefineLiteral()
{
	string Text = "#define LOOKS_LIKE";
	return Text.length();
}
/** @end */

/**
 * @begin include-looking-comment
 * @summary A line comment may contain #include text.
 * @topic SourceOnly
 */
int Count()
{
	// #include "looks.as"
	return 1;
}
/** @end */
