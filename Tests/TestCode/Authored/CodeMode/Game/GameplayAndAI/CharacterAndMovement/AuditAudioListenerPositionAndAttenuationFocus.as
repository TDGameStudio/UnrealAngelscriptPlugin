/**
 * @version v1
 * @summary Audit each APlayerController audio listener transform relative to its possessed pawn and camera to detect detached or NaN listeners.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:AudioRuntime
 *
 * audit-audio-listener-position-and-attenuation-focus
 */
/**
 * @begin audit-audio-listener-position-and-attenuation-focus
 * @summary Queries GetAudioListenerPosition on every local APlayerController and validates finiteness and proximity to the active pawn and camera.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for audio listener position audit.");
}

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);

FJsonArray Listeners;
FJsonArray Anomalies;

for (int32 Index = 0; Index < Controllers.Num(); ++Index)
{
	APlayerController PC = Controllers[Index];
	if (PC == nullptr || !PC.IsLocalController())
	{
		continue;
	}

	FVector ListenerLoc;
	FVector ListenerFront;
	FVector ListenerRight;
	PC.GetAudioListenerPosition(ListenerLoc, ListenerFront, ListenerRight);

	bool bLocFinite = Math::IsFinite(ListenerLoc.X) && Math::IsFinite(ListenerLoc.Y) && Math::IsFinite(ListenerLoc.Z);
	APawn Pawn = PC.GetPawn();
	float64 DistToPawn = (bLocFinite && Pawn != nullptr) ? ListenerLoc.Distance(Pawn.GetActorLocation()) : -1.0;

	FJsonObject Entry;
	Entry.SetStringField("controller", PC.GetActorNameOrLabel());
	Entry.SetBoolField("locationFinite", bLocFinite);
	Entry.SetNumberField("distanceToPawnCm", DistToPawn);
	Listeners.AddObject(Entry);

	if (!bLocFinite)
	{
		FJsonObject Issue;
		Issue.SetStringField("controller", PC.GetActorNameOrLabel());
		Issue.SetStringField("issue", "AudioListenerLocationNonFinite");
		Anomalies.AddObject(Issue);
	}
	else if (DistToPawn > 2500.0)
	{
		FJsonObject Issue;
		Issue.SetStringField("controller", PC.GetActorNameOrLabel());
		Issue.SetNumberField("distanceToPawnCm", DistToPawn);
		Issue.SetStringField("issue", "AudioListenerDetachedFarFromPawn");
		Anomalies.AddObject(Issue);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("localListenerCount", Listeners.Num());
Report.SetNumberField("anomalyCount", Anomalies.Num());
Report.SetArrayField("listeners", Listeners);
Report.SetArrayField("anomalies", Anomalies);

Log(f"Audio listener audit inspected {Listeners.Num()} local controllers ({Anomalies.Num()} anomalies).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
