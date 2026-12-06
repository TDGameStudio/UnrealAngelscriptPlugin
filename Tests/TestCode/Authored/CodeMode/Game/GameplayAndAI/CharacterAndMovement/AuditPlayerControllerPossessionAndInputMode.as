/**
 * @version v1
 * @summary Audit live APlayerController instances for missing pawn possession, disabled input, cursor lock state, and camera manager validity.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:GameplayFramework
 *
 * audit-player-controller-possession-and-input-mode
 */
/**
 * @begin audit-player-controller-possession-and-input-mode
 * @summary Inspects every APlayerController in the world for pawn links, input enablement, mouse cursor flags, and PlayerCameraManager health.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for PlayerController audit.");
}

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);

FJsonArray ControllerStates;
FJsonArray Issues;

for (int32 Index = 0; Index < Controllers.Num(); ++Index)
{
	APlayerController PC = Controllers[Index];
	if (PC == nullptr)
	{
		continue;
	}

	APawn ControlledPawn = PC.GetPawn();
	APlayerCameraManager CamMgr = PC.PlayerCameraManager;
	bool bInputEnabled = PC.InputEnabled();
	bool bMoveIgnored = PC.IsMoveInputIgnored();
	bool bLookIgnored = PC.IsLookInputIgnored();

	FJsonObject State;
	State.SetStringField("controller", PC.GetActorNameOrLabel());
	State.SetBoolField("isLocalController", PC.IsLocalController());
	State.SetStringField("pawn", ControlledPawn != nullptr ? ControlledPawn.GetActorNameOrLabel() : "None");
	State.SetBoolField("inputEnabled", bInputEnabled);
	State.SetBoolField("moveInputIgnored", bMoveIgnored);
	State.SetBoolField("lookInputIgnored", bLookIgnored);
	State.SetBoolField("showMouseCursor", PC.bShowMouseCursor);
	State.SetBoolField("hasCameraManager", CamMgr != nullptr);
	ControllerStates.AddObject(State);

	if (ControlledPawn == nullptr)
	{
		FJsonObject Issue;
		Issue.SetStringField("controller", PC.GetActorNameOrLabel());
		Issue.SetStringField("issue", "PlayerControllerHasNullPawn");
		Issues.AddObject(Issue);
	}

	if (!bInputEnabled || (bMoveIgnored && bLookIgnored))
	{
		FJsonObject Issue;
		Issue.SetStringField("controller", PC.GetActorNameOrLabel());
		Issue.SetStringField("issue", "PlayerControllerInputBlocked");
		Issue.SetBoolField("inputEnabled", bInputEnabled);
		Issue.SetBoolField("moveInputIgnored", bMoveIgnored);
		Issue.SetBoolField("lookInputIgnored", bLookIgnored);
		Issues.AddObject(Issue);
	}

	if (CamMgr == nullptr && PC.IsLocalController())
	{
		FJsonObject Issue;
		Issue.SetStringField("controller", PC.GetActorNameOrLabel());
		Issue.SetStringField("issue", "LocalPlayerControllerMissingCameraManager");
		Issues.AddObject(Issue);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("controllerCount", Controllers.Num());
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("controllers", ControllerStates);
Report.SetArrayField("issues", Issues);

Log(f"PlayerController audit inspected {Controllers.Num()} controllers ({Issues.Num()} issues).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
