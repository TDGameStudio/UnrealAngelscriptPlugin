/**
 * @summary TSoftObjectPtr C++ <-> AS round-trip tests via static UAngelscriptContainerTestLibrary.
 * @topic Containers, TSoftObjectPtr, GameHost, RoundTrip, UObject
 */

/**
 * @begin SoftObjectPtrRoundTrip
 * @summary TSoftObjectPtr pending, resolved, and null round-trip through EchoSoftObjectPtr.
 */
UCLASS()
class UTSoftObjectPtrRoundTripObject : UObject
{
}

bool Verify_SoftObjectPtrRoundTrip()
{
	FSoftObjectPath PendingPath("/Game/AngelscriptTest/RoundTripPkg.RoundTripAsset");
	TSoftObjectPtr<UObject> Pending(PendingPath);
	TSoftObjectPtr<UObject> EchoPending = UAngelscriptContainerTestLibrary::EchoSoftObjectPtr(Pending);
	if (EchoPending.ToSoftObjectPath() != PendingPath || !EchoPending.IsPending())
	{
		return false;
	}

	UObject Live = NewObject(GetTransientPackage(), UTSoftObjectPtrRoundTripObject::StaticClass(), FName("TSoftPtrRT_Live"), true);
	if (Live == nullptr)
	{
		return false;
	}

	TSoftObjectPtr<UObject> Resolved = Live;
	TSoftObjectPtr<UObject> EchoResolved = UAngelscriptContainerTestLibrary::EchoSoftObjectPtr(Resolved);
	if (!EchoResolved.IsValid() || EchoResolved.Get() != Live)
	{
		return false;
	}

	TSoftObjectPtr<UObject> Empty;
	TSoftObjectPtr<UObject> EchoEmpty = UAngelscriptContainerTestLibrary::EchoSoftObjectPtr(Empty);
	return EchoEmpty.IsNull();
}
/** @end */
