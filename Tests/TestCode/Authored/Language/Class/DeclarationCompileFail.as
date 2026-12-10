/**
 * @summary Class declaration forms that do not compile.
 * @topic Language, Class, CoreTest, CompileFail
 */

/**
 * @begin invalid-class-without-name
 * @summary A class with no name is rejected.
 * @topic Negative
 */
class
{
	int Value;
}
/** @end */

/**
 * @begin invalid-class-without-braces
 * @summary A trailing semicolon is not a class body.
 * @topic Negative
 */
class ANode;
/** @end */

/**
 * @begin invalid-duplicate-class-name
 * @summary Repeating the same class name is rejected.
 * @topic Negative
 */
class ANode
{
	int X;
}

class ANode
{
	int Y;
}
/** @end */

/**
 * @begin invalid-unknown-member-on-empty
 * @summary An empty class has no members to read.
 * @topic Negative
 */
class AEmpty
{
}

int Test()
{
	AEmpty Object;
	return Object.Missing;
}
/** @end */
