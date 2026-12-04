/**
 * @version v1
 * @summary Resolving an empty FSoftObjectPath returns nullptr and fails strict check.
 * @topic Containers
 * @topic SoftObjectPath
 * @topic RuntimeFail
 *
 * ResolveNullPathThrows // runtime failure observation
 */
/**
 * @begin ResolveNullPathThrows
 * @summary Resolving an empty FSoftObjectPath returns nullptr and fails strict check.
 * @topic Containers
 */
bool ResolveNullPathThrows()
{
	FSoftObjectPath EmptyPath;
	UObject Obj = EmptyPath.ResolveObject();
	if (Obj == nullptr)
	{
		Throw("Empty FSoftObjectPath resolved to nullptr");
	}
	return false;
}
/** @end */
