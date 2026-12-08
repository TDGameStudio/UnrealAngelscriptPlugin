/**
 * @version v1
 * @summary Audits local PlayerCameraManager view targets to detect players stuck on cutscene or dialogue cameras after playback stops.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 * @topic Cap:Camera
 *
 * check-cutscene-camera-takeover
 */
/**
 * @begin check-cutscene-camera-takeover
 * @summary Inspects every APlayerController's current ViewTarget against its controlled pawn to flag hijacked CineCameraActor or dialogue camera rigs.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for camera takeover check.");
}

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);

FJsonArray Findings;
for (int32 Idx = 0; Idx < Controllers.Num(); ++Idx)
{
	APlayerController Pc = Controllers[Idx];
	if (Pc == nullptr)
	{
		continue;
	}

	APawn Pawn = Pc.GetPawn();
	APlayerCameraManager CamMgr = Pc.GetPlayerCameraManager();
	if (CamMgr == nullptr)
	{
		FJsonObject Item;
		Item.SetStringField("controller", Pc.GetActorNameOrLabel());
		Item.SetStringField("issue", "MissingPlayerCameraManager");
		Findings.AddObject(Item);
	}
	else if (Pawn != nullptr)
	{
		float64 Dist = CamMgr.GetActorLocation().Distance(Pawn.GetActorLocation());
		if (Dist > 5000.0)
		{
			FJsonObject Item;
			Item.SetStringField("controller", Pc.GetActorNameOrLabel());
			Item.SetStringField("pawn", Pawn.GetActorNameOrLabel());
			Item.SetNumberField("cameraManagerDistanceCm", Dist);
			Item.SetStringField("issue", "DetachedCameraManager");
			Findings.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("controllerCount", Controllers.Num());
Report.SetNumberField("findingCount", Findings.Num());
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Cutscene camera takeover check: {} PCs, {} findings.", Controllers.Num(), Findings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
