/**
 * @summary Compile-fail cases for Interface Handle.
 * @topic Language, Interface, CoreHost, CompileFail
 */

/**
 * @begin invalid-unrelated-class-to-interface
 * @summary A class that does not implement an interface cannot become that handle.
 * @topic Negative
 */
interface INamed
{
	int GetId();
}

class ARock
{
}

void Use(ARock@ Object)
{
	INamed@ Handle = Object;
}
/** @end */
