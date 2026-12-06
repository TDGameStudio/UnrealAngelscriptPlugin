/**
 * @version v1
 * @summary Locates level actors with negative scale or extreme elevation, selects the worst offender in the editor, and computes an ideal viewport framing camera pose.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:EditorWorkflow
 * @topic Cap:ActorScene
 *
 * frame-offending-level-actors-in-viewport
 */
/**
 * @begin frame-offending-level-actors-in-viewport
 * @summary Scans level actors for negative scale or out-of-bounds Z height, selects the worst actor via UEditorActorSubsystem, and reports framing coordinates.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for offending actor framing.");
}

UEditorActorSubsystem ActorSubsystem = UEditorActorSubsystem::Get();
if (ActorSubsystem == nullptr)
{
	Throw("UEditorActorSubsystem is unavailable outside an editor session.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

AActor WorstOffender = nullptr;
float64 WorstSeverity = -1.0;
FString WorstReason = "";
FJsonArray Offenders;
const float64 MaxSafeElevation = 50000.0;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Current = AllActors[Index];
	if (Current == nullptr || Current.IsHidden())
	{
		continue;
	}

	FVector Scale = Current.GetActorScale3D();
	FVector Location = Current.GetActorLocation();
	bool bHasNegativeScale = Scale.X < 0.0 || Scale.Y < 0.0 || Scale.Z < 0.0;
	bool bExtremeZ = Math::Abs(Location.Z) > MaxSafeElevation;

	if (!bHasNegativeScale && !bExtremeZ)
	{
		continue;
	}

	float64 Severity = bHasNegativeScale ? 100.0 : (Math::Abs(Location.Z) / MaxSafeElevation) * 50.0;
	FString Reason = bHasNegativeScale ? "NegativeScale" : "ExtremeElevation";

	FJsonObject Entry;
	Entry.SetStringField("actor", Current.GetActorNameOrLabel());
	Entry.SetStringField("reason", Reason);
	Entry.SetNumberField("severity", Severity);
	Offenders.AddObject(Entry);

	if (Severity > WorstSeverity)
	{
		WorstSeverity = Severity;
		WorstOffender = Current;
		WorstReason = Reason;
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("scannedActors", AllActors.Num());
Report.SetNumberField("offenderCount", Offenders.Num());
Report.SetArrayField("offenders", Offenders);

if (WorstOffender != nullptr)
{
	TArray<AActor> ToSelect;
	ToSelect.Add(WorstOffender);
	ActorSubsystem.SetSelectedLevelActors(ToSelect);

	FVector TargetLocation = WorstOffender.GetActorLocation();
	FVector FramingCameraPos = TargetLocation + FVector(-450.0, -450.0, 320.0);

	FJsonObject Framing;
	Framing.SetStringField("selectedActor", WorstOffender.GetActorNameOrLabel());
	Framing.SetStringField("reason", WorstReason);
	Framing.SetNumberField("cameraX", FramingCameraPos.X);
	Framing.SetNumberField("cameraY", FramingCameraPos.Y);
	Framing.SetNumberField("cameraZ", FramingCameraPos.Z);
	Report.SetObjectField("framingTarget", Framing);

	CodeMode::SessionSet("LastFramedOffender", WorstOffender.GetActorNameOrLabel());
	Warning(f"Selected offending actor {WorstOffender.GetActorNameOrLabel()} ({WorstReason}) for viewport framing.");
}
else
{
	Log(f"No offending actors detected among {AllActors.Num()} level actors.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
