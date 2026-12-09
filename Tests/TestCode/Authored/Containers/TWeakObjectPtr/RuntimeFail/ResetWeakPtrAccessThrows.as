/**
 * @summary Reading a TWeakObjectPtr after Reset triggers runtime failure.
 * @topic Containers, TWeakObjectPtr, GameHost, RuntimeFail
 */

/**
 * @begin ResetWeakPtrAccessThrows
 * @summary Reading a TWeakObjectPtr after Reset triggers runtime failure.
 */
bool ResetWeakPtrAccessThrows()
{
	TWeakObjectPtr<UObject> Weak;
	Weak = nullptr;
	UObject Resolved = Weak.Get();
	if (Resolved == nullptr)
	{
		Throw("TWeakObjectPtr returned nullptr after reset");
	}
	return false;
}
/** @end */
