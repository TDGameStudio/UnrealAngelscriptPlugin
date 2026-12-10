/**
 * @summary LoadAsync of TSoftObjectPtr<AActor> throws Actor soft references cannot be loaded, stream the level in instead.
 * @topic Containers, TSoftObjectPtr, GameTest, RuntimeFail
 */

/**
 * @begin LoadAsyncActorForbidden
 * @summary LoadAsync of TSoftObjectPtr<AActor> throws Actor soft references cannot be loaded, stream the level in instead.
 */
void LoadAsyncActorForbidden()
{
	FOnSoftObjectLoaded OnLoaded;
	TSoftObjectPtr<AActor> ActorRef;
	ActorRef.LoadAsync(OnLoaded);
}
/** @end */
