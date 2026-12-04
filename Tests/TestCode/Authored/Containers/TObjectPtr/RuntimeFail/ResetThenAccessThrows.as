/**
 * @version v1
 * @summary Accessing a TObjectPtr after clearing it triggers runtime failure.
 * @topic Containers
 * @topic TObjectPtr
 * @topic RuntimeFail
 *
 * ResetThenAccessThrows // runtime failure observation
 */
/**
 * @begin ResetThenAccessThrows
 * @summary Accessing a TObjectPtr after clearing it triggers runtime failure.
 * @topic Containers
 */
bool ResetThenAccessThrows()
{
	TObjectPtr<UObject> Ptr;
	Ptr = nullptr;
	if (!Ptr.IsValid())
	{
		Throw("TObjectPtr invalid after reset");
	}
	return false;
}
/** @end */
