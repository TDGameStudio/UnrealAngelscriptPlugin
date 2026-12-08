/**
 * @version v1
 * @summary Audits PlayerController move/look input-lock refcounts and cursor state to catch input lockouts after cutscene skip or abort.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:Input
 * @topic Cap:RuntimeDeepDebug
 *
 * verify-input-lock-post-cutscene
 */
/**
 * @begin verify-input-lock-post-cutscene
 * @summary Inspects APlayerController IgnoreMoveInput, IgnoreLookInput, bCinematicMode, and InputEnabled flags when no cutscene or dialogue is active.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for player input-lock restoration audit.");
}

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);

int32 AuditedPlayers = 0;
FJsonArray LockedPlayers;

for (int32 i = 0; i < Controllers.Num(); ++i)
{
	APlayerController PC = Controllers[i];
	if (PC == nullptr)
	{
		continue;
	}

	AuditedPlayers += 1;
	bool bCutsceneActive = PC.ActorHasTag(FName("State:InCutscene")) || PC.ActorHasTag(FName("State:InDialogue"));
	if (bCutsceneActive)
	{
		continue;
	}

	FPlayerInputLockSnapshot LockState = InputDebug::GetPlayerControllerInputLockState(PC);
	bool bMoveLocked = (LockState.IgnoreMoveInputCount > 0);
	bool bLookLocked = (LockState.IgnoreLookInputCount > 0);
	bool bInputDisabled = (!LockState.bInputEnabled);
	bool bCinematicFlagStuck = (LockState.bInCinematicMode);
	bool bCursorLeaked = (LockState.bShowMouseCursor && !LockState.bHasOpenModalMenu);

	if (bMoveLocked || bLookLocked || bInputDisabled || bCinematicFlagStuck || bCursorLeaked)
	{
		FJsonObject Entry;
		Entry.SetStringField("playerController", PC.GetActorNameOrLabel());
		Entry.SetNumberField("ignoreMoveInputCount", LockState.IgnoreMoveInputCount);
		Entry.SetNumberField("ignoreLookInputCount", LockState.IgnoreLookInputCount);
		Entry.SetBoolField("inputEnabled", LockState.bInputEnabled);
		Entry.SetBoolField("inCinematicMode", LockState.bInCinematicMode);
		Entry.SetBoolField("showMouseCursor", LockState.bShowMouseCursor);
		LockedPlayers.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("auditedPlayers", AuditedPlayers);
Report.SetNumberField("lockedPlayerCount", LockedPlayers.Num());
Report.SetArrayField("lockedPlayers", LockedPlayers);

if (LockedPlayers.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Player input-lock restoration audit detected {} players with leaked cutscene input locks.", LockedPlayers.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Player input-lock restoration audit passed across {} player controllers.", AuditedPlayers);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
