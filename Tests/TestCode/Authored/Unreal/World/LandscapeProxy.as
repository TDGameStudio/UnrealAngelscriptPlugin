/**
 * @summary LandscapeProxy host API observes merged from Bindings leftovers.
 * @topic Unreal, World, GameTest
 */

/**
 * @begin get-height-at-location
 * @summary landscape does not transfer ownership.
 * @topic Deferred
 */
bool ObserveGetHeightAtLocationNominal(ALandscapeProxy Landscape, const FVector& Location, bool bExpectSample)
{
	if (Landscape == nullptr)
	{
		throw("TS_LandscapeProxy_Queries_01 setup: required Landscape is null");
	}
	float32 Height = -1.0;
	bool bSampled = Landscape.GetHeightAtLocation(Location, Height);
	if (bExpectSample)
	{
		return bSampled;
	}
	return !bSampled && Height == -1.0;
}
/** @end */
