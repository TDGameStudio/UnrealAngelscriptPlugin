/**
 * @summary Verifies fail-closed rejection of a reflected USTRUCT(BlueprintType) declaration in a transient Code Mode module.
 * @topic CodeMode, GameTest, Shared, Safety, CodeModeBind, CodeModeNegative, Status:SupportedNow, Fixture:SharedOnly, Access:ReadOnly, ExpectedOutcome:GuardReject, Cap:TypeDeclarationGuard
 */

/**
 * @begin reject-transient-ustruct-blueprint-type
 * @summary Declares a reflected USTRUCT record in FullSource mode so transient module type guards block struct registration fail-closed.
 * @topic CodeMode
 */
USTRUCT(BlueprintType)
struct FTransientGuardRecord
{
	UPROPERTY()
	FString AssetPath;

	UPROPERTY()
	int32 WarningCount = 0;

	UPROPERTY()
	bool bBlocking = false;
}

void Main()
{
	UE_LOGFMT(LogAngelscript, Log, "Transient USTRUCT(BlueprintType) declaration must never compile into a transient module.");
}
/** @end */
