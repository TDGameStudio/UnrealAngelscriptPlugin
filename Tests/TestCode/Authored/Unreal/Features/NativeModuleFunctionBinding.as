/**
 * @summary ModuleBinding host API observes verifying UObject/UClass reflective and generated bindings.
 * @topic Unreal, Features, GameHost, Positive
 */

/**
 * @begin aactor-staticclass-stays-callable
 * @summary AActor::StaticClass stays callable.
 */
bool ObserveSurface001Nominal()
{
	UClass ActorClass = AActor::StaticClass();
	UObject NullObject = nullptr;
	return ActorClass != nullptr && NullObject == nullptr;
}
/** @end */
