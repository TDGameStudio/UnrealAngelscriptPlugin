/**
 * @summary Ordinary, escaped, concatenated, and live heredoc string literals.
 * @topic Language, Syntax, CoreHost, Positive, JIT
 */

/**
 * @begin string-literal-assignment
 * @summary A string local assigned from a quoted literal.
 */
string Literal()
{
	string Text = "Hello World";
	return Text;
}
/** @end */

/**
 * @begin empty-string-literal
 * @summary An empty quoted string assigned to a local.
 */
string Empty()
{
	string Text = "";
	return Text;
}
/** @end */

/**
 * @begin string-escape-sequences
 * @summary Newline, tab, quote, and backslash escapes in a quoted string.
 */
string Escapes()
{
	return "Line1\nLine2\t\"\\";
}
/** @end */

/**
 * @begin string-concat-in-declaration
 * @summary Adjacent quoted strings joined with plus in a declaration.
 */
string Combined()
{
	string Text = "Hello" + " World";
	return Text;
}
/** @end */

/**
 * @begin heredoc-string-literal
 * @summary A live triple-quoted heredoc assigned to a string local.
 */
string Heredoc()
{
	string Text = """
hello
world
""";
	return Text;
}
/** @end */
