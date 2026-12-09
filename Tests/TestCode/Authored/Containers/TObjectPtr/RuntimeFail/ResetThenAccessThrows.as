/**
 * @summary Accessing a TObjectPtr after clearing it triggers runtime failure.
 * @topic Containers, TObjectPtr, GameHost, RuntimeFail
 */

/**
 * @begin ResetThenAccessThrows
 * @summary Accessing a TObjectPtr after clearing it triggers runtime failure.
 */
bool ResetThenAccessThrows()
{
	TObjectPtr<UObject> Ptr;
	Ptr = nullptr;
	if (Ptr.Get() == nullptr)
	{
		Throw("TObjectPtr invalid after reset");
	}
	return false;
}
/** @end */
