/**
 * @version v1
 * @summary Dereferencing an uninitialized TObjectPtr triggers runtime failure.
 * @topic Containers
 * @topic TObjectPtr
 * @topic RuntimeFail
 *
 * DereferenceNullPtrThrows // runtime failure observation
 */
/**
 * @begin DereferenceNullPtrThrows
 * @summary Dereferencing an uninitialized TObjectPtr triggers runtime failure.
 * @topic Containers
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
