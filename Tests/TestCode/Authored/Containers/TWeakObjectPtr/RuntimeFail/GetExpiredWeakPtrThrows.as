/**
 * @summary Reading an unset TWeakObjectPtr triggers runtime failure.
 * @topic Containers, TWeakObjectPtr, GameTest, RuntimeFail
 */

/**
 * @begin GetExpiredWeakPtrThrows
 * @summary Reading an unset TWeakObjectPtr triggers runtime failure.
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
