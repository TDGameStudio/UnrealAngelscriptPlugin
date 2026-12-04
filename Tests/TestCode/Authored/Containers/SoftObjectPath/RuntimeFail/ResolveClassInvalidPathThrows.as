/**
 * @version v1
 * @summary Resolving a malformed FSoftClassPath triggers runtime guard.
 * @topic Containers
 * @topic SoftObjectPath
 * @topic RuntimeFail
 *
 * ResolveClassInvalidPathThrows // runtime failure observation
 */
/**
 * @begin ResolveClassInvalidPathThrows
 * @summary Resolving a malformed FSoftClassPath triggers runtime guard.
 * @topic Containers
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
