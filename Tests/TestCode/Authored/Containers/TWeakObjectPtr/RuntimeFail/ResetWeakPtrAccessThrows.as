/**
 * @version v1
 * @summary Reading a TWeakObjectPtr after Reset triggers runtime failure.
 * @topic Containers
 * @topic TWeakObjectPtr
 * @topic RuntimeFail
 *
 * ResetWeakPtrAccessThrows // runtime failure observation
 */
/**
 * @begin ResetWeakPtrAccessThrows
 * @summary Reading a TWeakObjectPtr after Reset triggers runtime failure.
 * @topic Containers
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
