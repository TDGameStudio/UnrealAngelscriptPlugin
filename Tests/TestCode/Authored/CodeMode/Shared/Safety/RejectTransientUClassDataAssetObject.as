/**
 * @version v1
 * @summary Verifies fail-closed rejection of a reflected UCLASS UDataAsset subclass declared in a transient Code Mode module.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic CodeModeNegative
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:GuardReject
 * @topic Cap:TypeDeclarationGuard
 *
 * reject-transient-uclass-data-asset-object
 */
/**
 * @begin reject-transient-uclass-data-asset-object
 * @summary Declares a UDataAsset subclass with reflected properties in FullSource mode to trigger fail-closed type declaration rejection.
 * @topic CodeMode
 */
UCLASS()
class UTransientGuardDataAsset : UDataAsset
{
	UPROPERTY()
	FName ProfileId = FName("DefaultGuard");

	UPROPERTY()
	int32 MaxBudget = 64;
}

void Main()
{
	UE_LOGFMT(LogAngelscript, Log, "Transient UDataAsset subclass declaration must fail closed before execution.");
}
/** @end */
