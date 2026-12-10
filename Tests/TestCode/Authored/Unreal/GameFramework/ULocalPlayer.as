/**
 * @summary ULocalPlayer host API observes merged from Bindings leftovers.
 * @topic Unreal, GameFramework, GameTest
 */

/**
 * @begin get-game-instance
 * @summary is setup failure.
 * @topic Deferred
 */
bool ObserveGetGameInstanceNominal(ULocalPlayer LocalPlayer, UGameInstance ExpectedInstance)
{
	if (LocalPlayer == nullptr)
	{
		throw("TS_ULocalPlayer_Queries_01 setup: required LocalPlayer is null");
	}
	return LocalPlayer.GetGameInstance() == ExpectedInstance;
}
/** @end */

/**
 * @begin get-controller-id
 * @summary is setup failure.
 * @topic Deferred
 */
bool ObserveGetControllerIdNominal(ULocalPlayer LocalPlayer, int32 ExpectedControllerId)
{
	if (LocalPlayer == nullptr)
	{
		throw("TS_ULocalPlayer_Queries_01 setup: required LocalPlayer is null");
	}
	int32 ControllerId = LocalPlayer.GetControllerId();
	UGameInstance GameInstance = LocalPlayer.GetGameInstance();
	if (GameInstance == nullptr)
	{
		throw("TS_ULocalPlayer_Queries_01 setup: required GameInstance is null");
	}
	ULocalPlayer ByController = GameInstance.FindLocalPlayerFromControllerId(ControllerId);
	return ControllerId == ExpectedControllerId && ByController == LocalPlayer;
}
/** @end */
