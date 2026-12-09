/**
 * @summary TObjectPtr C++ <-> AS round-trip tests via static UAngelscriptContainerTestLibrary.
 * @topic Containers, TObjectPtr, GameHost, RoundTrip, UObject
 */

/**
 * @begin ObjectPtrRoundTrip
 * @summary TObjectPtr live and null round-trip through EchoObjectPtr.
 */
UCLASS()
class UTObjectPtrRoundTripObject : UObject
{
}

bool Verify_ObjectPtrRoundTrip()
{
	UObject Target = NewObject(GetTransientPackage(), UTObjectPtrRoundTripObject::StaticClass(), FName("TObjPtrRT_Target"), true);
	if (Target == nullptr)
	{
		return false;
	}

	TObjectPtr<UObject> Ptr = Target;
	UObject Echoed = UAngelscriptContainerTestLibrary::EchoObjectPtr(Ptr);
	if (Echoed != Target)
	{
		return false;
	}

	TObjectPtr<UObject> NullPtr;
	return UAngelscriptContainerTestLibrary::EchoObjectPtr(NullPtr) == nullptr;
}
/** @end */
