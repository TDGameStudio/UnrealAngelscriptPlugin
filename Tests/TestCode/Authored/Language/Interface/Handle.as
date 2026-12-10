/**
 * @summary Interface handles, class-to-interface assignment, nullptr, and Cast.
 * @topic Language, Interface, JIT
 */

/**
 * @begin interface-handle-local
 * @summary A local variable typed as an interface handle.
 * @topic CoreTest
 */
interface INamed
{
	int GetId();
}

void Use()
{
	INamed@ Handle;
}
/** @end */

/**
 * @begin class-to-interface-handle
 * @summary A class handle assigns to an interface handle of an implemented type.
 * @topic CoreTest
 */
interface INamed
{
	int GetId();
}

class APerson : INamed
{
	int GetId()
	{
		return 1;
	}
}

void Use(APerson@ Object)
{
	INamed@ Handle = Object;
}
/** @end */

/**
 * @begin interface-handle-null
 * @summary An interface handle may be initialized with nullptr.
 * @topic CoreTest
 */
interface INamed
{
	int GetId();
}

void Use()
{
	INamed@ Handle = nullptr;
}
/** @end */

/**
 * @begin cast-to-interface-handle
 * @summary Cast converts a class handle to an interface handle.
 * @topic RuntimeTest, Deferred
 */
interface INamed
{
	int GetId();
}

class APerson : INamed
{
	int GetId()
	{
		return 1;
	}
}

void Use(APerson@ Object)
{
	INamed@ Handle = Cast<INamed>(Object);
}
/** @end */
