/**
 * @summary Dereferencing an uninitialized TObjectPtr triggers runtime failure.
 * @topic Containers, TObjectPtr, GameHost, RuntimeFail
 */

/**
 * @begin DereferenceNullPtrThrows
 * @summary Dereferencing an uninitialized TObjectPtr triggers runtime failure.
 */
bool DereferenceNullPtrThrows()
{
	TObjectPtr<UObject> NullPtr;
	UObject Raw = NullPtr.Get();
	if (Raw == nullptr)
	{
		Throw("Dereferenced null TObjectPtr");
	}
	return false;
}
/** @end */
