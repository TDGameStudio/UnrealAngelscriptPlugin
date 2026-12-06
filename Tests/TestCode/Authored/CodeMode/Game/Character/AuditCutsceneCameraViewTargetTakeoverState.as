/**
 * @version v1
 * @summary Audits local PlayerCameraManager view targets to detect players stuck on cutscene or dialogue cameras after playback stops.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 * @topic Cap:Camera
 *
 * audit-cutscene-camera-view-target-takeover-state
 */
/**
 * @begin audit-cutscene-camera-view-target-takeover-state
 * @summary Inspects every APlayerController's current ViewTarget against its controlled pawn to flag hijacked CineCameraActor or dialogue camera rigs.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for cutscene camera takeover audit.");
}

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);

int32 AuditedPlayers = 0;
FJsonArray HijackedViews;

for (int32 i = 0; i < Controllers.Num(); ++i)
{
	APlayerController PC = Controllers[i];
	if (PC == nullptr)
	{
		continue;
	}

	AuditedPlayers += 1;
	APawn Pawn = PC.GetControlledPawn();
	AActor ViewTarget = PC.GetViewTarget();
	bool bInCutsceneTag = PC.ActorHasTag(n"State:InCutscene") || PC.ActorHasTag(n"State:InDialogue");

	if (ViewTarget == nullptr)
	{
		FJsonObject NullEntry;
		NullEntry.SetStringField("playerController", PC.GetActorNameOrLabel());
		NullEntry.SetStringField("issue", "NullViewTarget");
		HijackedViews.AddObject(NullEntry);
		continue;
	}

	bool bViewIsExternalCamera = (Pawn != nullptr && ViewTarget != Pawn && ViewTarget != PC);
	bool bExternalCineCamera = ViewTarget.GetClass().GetName().Contains("CineCamera") || ViewTarget.ActorHasTag(n"CutsceneCamera") || ViewTarget.ActorHasTag(n"DialogueCamera");

	if (!bInCutsceneTag && (bExternalCineCamera || bViewIsExternalCamera))
	{
		FJsonObject Entry;
		Entry.SetStringField("playerController", PC.GetActorNameOrLabel());
		Entry.SetStringField("controlledPawn", (Pawn != nullptr) ? Pawn.GetActorNameOrLabel() : "<None>");
		Entry.SetStringField("viewTarget", ViewTarget.GetActorNameOrLabel());
		Entry.SetStringField("viewTargetClass", ViewTarget.GetClass().GetName());
		Entry.SetBoolField("isCineOrDialogueCamera", bExternalCineCamera);
		HijackedViews.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("auditedPlayers", AuditedPlayers);
Report.SetNumberField("hijackedViewCount", HijackedViews.Num());
Report.SetArrayField("hijackedViews", HijackedViews);

if (HijackedViews.Num() > 0)
{
	Warning(f"Cutscene camera takeover audit detected {HijackedViews.Num()} players stuck on external view targets.");
}
else
{
	Log(f"Cutscene camera view target audit clean across {AuditedPlayers} player controllers.");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
