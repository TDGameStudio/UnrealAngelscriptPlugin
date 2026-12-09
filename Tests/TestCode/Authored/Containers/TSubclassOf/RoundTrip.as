/**
 * @summary TSubclassOf C++ <-> AS round-trip tests via static UAngelscriptContainerTestLibrary.
 * @topic Containers, TSubclassOf, GameHost, RoundTrip, UObject
 */

/**
 * @begin SubclassOfRoundTrip
 * @summary TSubclassOf live class and null round-trip through EchoSubclassOf.
 */
UCLASS()
class UTSubclassOfRoundTripObject : UObject
{
}

bool Verify_SubclassOfRoundTrip()
{
	TSubclassOf<UObject> Held = UTSubclassOfRoundTripObject::StaticClass();
	TSubclassOf<UObject> Echoed = UAngelscriptContainerTestLibrary::EchoSubclassOf(Held);
	if (!Echoed.IsValid() || Echoed.Get() != UTSubclassOfRoundTripObject::StaticClass())
	{
		return false;
	}

	TSubclassOf<UObject> Empty;
	TSubclassOf<UObject> EchoEmpty = UAngelscriptContainerTestLibrary::EchoSubclassOf(Empty);
	return !EchoEmpty.IsValid();
}
/** @end */
