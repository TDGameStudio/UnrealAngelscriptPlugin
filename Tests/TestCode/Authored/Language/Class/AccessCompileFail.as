/**
 * @summary Access forms that do not compile.
 * @topic Language, Class, CoreTest, CompileFail
 */

/**
 * @begin invalid-private-field-from-outside
 * @summary A private field cannot be read from a free function.
 * @topic Negative
 */
class AHolder
{
	private int Secret;
}

int Test()
{
	AHolder Object;
	return Object.Secret;
}
/** @end */

/**
 * @begin invalid-protected-field-from-outside
 * @summary A protected field cannot be read from a free function.
 * @topic Negative
 */
class AHolder
{
	protected int Secret;
}

int Test()
{
	AHolder Object;
	return Object.Secret;
}
/** @end */
