/**
 * @version v1
 * @summary Reading an unset TWeakObjectPtr triggers runtime failure.
 * @topic Containers
 * @topic TWeakObjectPtr
 * @topic RuntimeFail
 *
 * GetExpiredWeakPtrThrows // runtime failure observation
 */
/**
 * @begin GetExpiredWeakPtrThrows
 * @summary Reading an unset TWeakObjectPtr triggers runtime failure.
 * @topic Containers
 */
bool GetExpiredWeakPtrThrows()
{
	TWeakObjectPtr<UObject> Weak;
	if (!Weak.IsValid())
	{
		Throw("TWeakObjectPtr is expired or unset");
	}
	return false;
}
/** @end */
