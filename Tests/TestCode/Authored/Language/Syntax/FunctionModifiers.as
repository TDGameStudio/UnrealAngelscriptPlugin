/**
 * @summary Standard access specifiers and freed identifiers (access, local, mixin).
 * @topic Language, Syntax, CoreHost, Positive, JIT
 */

/**
 * @begin freed-identifiers-function
 * @summary A function using access, local, and mixin as ordinary parameter names.
 */
int CombineIdentifiers(int access, int local, int mixin)
{
	return access + local + mixin;
}
/** @end */

/**
 * @begin standard-access-members
 * @summary A class using standard private and protected members.
 */
class AItem
{
	private int Secret = 1;
	protected int Shared = 2;
	int Read() const { return Secret + Shared; }
}
/** @end */
