/**
 * @version v1
 * @summary Verifies fail-closed rejection of a reflected UCLASS USceneComponent subclass in a transient Code Mode module.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic CodeModeNegative
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:GuardReject
 * @topic Cap:TypeDeclarationGuard
 *
 * reject-transient-uclass-scene-component
 */
/**
 * @begin reject-transient-uclass-scene-component
 * @summary Declares a USceneComponent subclass in FullSource mode so transient module type-registration guards reject it fail-closed.
 * @topic CodeMode
 */
UCLASS()
class UTransientGuardSceneComp : USceneComponent
{
	UPROPERTY()
	float32 ProbeRadius = 150.0f;
}

void Main()
{
	UE_LOGFMT(LogAngelscript, Log, "Transient USceneComponent subclass declaration must never register or execute.");
}
/** @end */
