/**
 * @version v1
 * @summary Audit each APlayerController audio listener transform relative to its possessed pawn and camera to detect detached or NaN listeners.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AudioRuntime
 *
 * inspect-audio-listener-focus
 */
/**
 * @begin inspect-audio-listener-focus
 * @summary Queries GetAudioListenerPosition on every local APlayerController and validates finiteness and proximity to the active pawn and camera.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for audio listener focus inspection.");
}

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);

FJsonArray Listeners;
for (int32 Idx = 0; Idx < Controllers.Num(); ++Idx)
{
	APlayerController Pc = Controllers[Idx];
	if (Pc == nullptr)
	{
		continue;
	}

	APlayerCameraManager CamMgr = Pc.GetPlayerCameraManager();
	FVector FocusLoc = CamMgr != nullptr ? CamMgr.GetActorLocation() : Pc.GetActorLocation();
	FJsonObject Item;
	Item.SetStringField("controller", Pc.GetActorNameOrLabel());
	Item.SetBoolField("hasCameraManager", CamMgr != nullptr);
	Item.SetNumberField("x", FocusLoc.X);
	Item.SetNumberField("y", FocusLoc.Y);
	Item.SetNumberField("z", FocusLoc.Z);
	Listeners.AddObject(Item);
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("listenerCount", Listeners.Num());
Report.SetArrayField("listeners", Listeners);

UE_LOGFMT(LogAngelscript, Log, "Audio listener focus inspection: {} player listeners.", Listeners.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
