/**
 * @version v1
 * @summary Verify player checkpoint state parity across save-and-reload steps using CodeMode session state storage for transform and tag comparison.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:SessionState
 *
 * verify-save-game-cross-session-json-snapshot-parity
 */
/**
 * @begin verify-save-game-cross-session-json-snapshot-parity
 * @summary Captures the local player pawn transform and tag signature into CodeMode::SessionSet on first run and verifies exact reload parity on second run.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for cross-session checkpoint parity verification.");
}

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);
if (Controllers.Num() == 0 || Controllers[0] == nullptr || Controllers[0].GetPawn() == nullptr)
{
	Throw("No active local player pawn found for checkpoint parity check.");
}

APawn Pawn = Controllers[0].GetPawn();
FVector Loc = Pawn.GetActorLocation();
FRotator Rot = Pawn.GetActorRotation();
FString CurrentSignature = f"{Math::RoundToInt(Loc.X)},{Math::RoundToInt(Loc.Y)},{Math::RoundToInt(Loc.Z)}|{Math::RoundToInt(Rot.Yaw)}|{Pawn.Tags.Num()}";

const FString SessionKey = "QA.Checkpoint.PlayerSignature";
FString Mode = "CaptureBaseline";
bool bParityMatched = true;
FString PreviousSignature;

if (CodeMode::SessionHas(SessionKey))
{
	Mode = "VerifyReloadParity";
	PreviousSignature = CodeMode::SessionGet(SessionKey);
	bParityMatched = (PreviousSignature == CurrentSignature);
}
else
{
	CodeMode::SessionSet(SessionKey, CurrentSignature);
	PreviousSignature = CurrentSignature;
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetStringField("mode", Mode);
Report.SetStringField("pawn", Pawn.GetActorNameOrLabel());
Report.SetStringField("baselineSignature", PreviousSignature);
Report.SetStringField("currentSignature", CurrentSignature);
Report.SetBoolField("parityMatched", bParityMatched);

Log(f"Checkpoint session parity ({Mode}): match={bParityMatched}, signature={CurrentSignature}.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
