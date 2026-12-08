/**
 * @version v1
 * @summary Standard access specifiers and freed identifiers (access, local, mixin).
 * @topic Language
 * @topic Syntax
 *
 * freed-identifiers-function       // A function using access, local, and mixin as ordinary parameter names.
 * standard-access-members          // A class using standard private and protected members.
 */
/**
 * @begin freed-identifiers-function
 * @summary A function using access, local, and mixin as ordinary parameter names.
 * @topic Syntax
 */
int CombineIdentifiers(int access, int local, int mixin)
{
	return access + local + mixin;
}
/** @end */
/**
 * @begin standard-access-members
 * @summary A class using standard private and protected members.
 * @topic Syntax
 */
class AItem
{
	private int Secret = 1;
	protected int Shared = 2;
	int Read() const { return Secret + Shared; }
}
/** @end */
