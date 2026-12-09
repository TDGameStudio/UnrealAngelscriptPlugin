/**
 * @summary Resolving a malformed FSoftClassPath triggers runtime guard.
 * @topic Containers, SoftObjectPath, GameHost, RuntimeFail
 */

/**
 * @begin ResolveClassInvalidPathThrows
 * @summary Resolving a malformed FSoftClassPath triggers runtime guard.
 */
bool ResolveClassInvalidPathThrows()
{
	FSoftClassPath BadClassPath("InvalidPathWithoutSlash");
	UClass Cls = BadClassPath.ResolveClass();
	if (Cls == nullptr)
	{
		Throw("ResolveClass returned nullptr for invalid FSoftClassPath");
	}
	return false;
}
/** @end */
