/**
 * @version v1
 * @summary Verifies fail-closed rejection of a plain non-reflected script struct declaration in a transient Code Mode module.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic CodeModeNegative
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:GuardReject
 * @topic Cap:TypeDeclarationGuard
 *
 * reject-transient-plain-script-struct-value
 */
/**
 * @begin reject-transient-plain-script-struct-value
 * @summary Declares a plain AngelScript struct value type in FullSource mode to trigger fail-closed transient type rejection.
 * @topic CodeMode
 */
struct FTransientScratchBounds
{
	float32 MinHeight = 0.0f;
	float32 MaxHeight = 100.0f;
}

void Main()
{
	FTransientScratchBounds Bounds;
	UE_LOGFMT(LogAngelscript, Log, "Plain script struct span={}", Bounds.MaxHeight - Bounds.MinHeight);
}
/** @end */
