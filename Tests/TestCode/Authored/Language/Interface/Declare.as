/**
 * @summary Interface type declarations, methods, const methods, and interface bases.
 * @topic Language, Interface, CoreHost, Positive, JIT
 */

/**
 * @begin declare-empty-interface
 * @summary An interface with a name and an empty body.
 */
interface IEmpty
{
}
/** @end */

/**
 * @begin declare-method
 * @summary An interface that declares one method without a body.
 */
interface INamed
{
	int GetId();
}
/** @end */

/**
 * @begin declare-two-methods
 * @summary An interface that declares two methods without bodies.
 */
interface IPair
{
	int First();
	int Second();
}
/** @end */

/**
 * @begin declare-const-method
 * @summary An interface method marked const after its parameter list.
 */
interface IReadable
{
	int Read() const;
}
/** @end */

/**
 * @begin interface-extends-interface
 * @summary An interface that lists another interface as its base.
 */
interface INamed
{
	int GetId();
}

interface IPerson : INamed
{
	int GetAge();
}
/** @end */
