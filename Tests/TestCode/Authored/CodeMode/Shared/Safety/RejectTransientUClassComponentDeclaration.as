/**
 * @version v1
 * @summary Verifies fail-closed rejection of a UCLASS UActorComponent subclass declared inside a transient Code Mode module.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic CodeModeNegative
 * @topic Status:SupportedNow
 * @topic Cap:TypeDeclarationGuard
 *
 * reject-transient-uclass-component-declaration
 */
/**
 * @begin reject-transient-uclass-component-declaration
 * @summary Attempts to register a UCLASS UActorComponent subclass in FullSource mode so the compiler guard rejects it before UClass creation.
 * @topic CodeMode
 */
UCLASS()
class UTransientAuditComponent : UActorComponent
{
	UPROPERTY()
	int32 AuditCounter = 0;
}

void Main()
{
	Log("Transient UActorComponent declaration must fail closed before execution.");
}
/** @end */
