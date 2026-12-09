/**
 * @summary Classes that implement one or more interfaces.
 * @topic Language, Interface, CoreHost, Positive, JIT
 */

/**
 * @begin implement-one-interface
 * @summary A class lists one interface in its base list.
 */
interface IMarker
{
}

class AWidget : IMarker
{
}
/** @end */

/**
 * @begin implement-method-body
 * @summary A class supplies a body for the interface method it implements.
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
/** @end */

/**
 * @begin implement-two-methods
 * @summary A class implements both methods declared by one interface.
 */
interface IPair
{
	int First();
	int Second();
}

class APair : IPair
{
	int First()
	{
		return 1;
	}

	int Second()
	{
		return 2;
	}
}
/** @end */

/**
 * @begin implement-multiple-interfaces
 * @summary A class lists two interfaces in its base list.
 */
interface IAlpha
{
}

interface IBeta
{
}

class APair : IAlpha, IBeta
{
}
/** @end */
