/**
 * @summary FSoftObjectPath C++ <-> AS round-trip tests via static UAngelscriptContainerTestLibrary.
 * @topic Containers, SoftObjectPath, GameHost, RoundTrip, UObject
 */

/**
 * @begin SoftObjectPathRoundTrip
 * @summary FSoftObjectPath valid and empty round-trip through EchoSoftObjectPath.
 */
bool Verify_SoftObjectPathRoundTrip()
{
	FSoftObjectPath Path("/Game/AngelscriptTest/RoundTripPkg.RoundTripAsset");
	FSoftObjectPath Echoed = UAngelscriptContainerTestLibrary::EchoSoftObjectPath(Path);
	if (Echoed != Path || Echoed.GetAssetName() != "RoundTripAsset")
	{
		return false;
	}

	FSoftObjectPath Empty;
	FSoftObjectPath EchoEmpty = UAngelscriptContainerTestLibrary::EchoSoftObjectPath(Empty);
	return EchoEmpty.IsNull();
}
/** @end */
