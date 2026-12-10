/**
 * @summary Resolving an empty FSoftObjectPath returns nullptr and fails strict check.
 * @topic Containers, SoftObjectPath, GameTest, RuntimeFail
 */

/**
 * @begin ResolveNullPathThrows
 * @summary Resolving an empty FSoftObjectPath returns nullptr and fails strict check.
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
