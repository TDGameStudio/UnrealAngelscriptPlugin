/**
 * @version v1
 * @summary Identifies world actors whose world-space bounding box exceeds 100 meters on any axis and therefore straddles excessive streaming cells.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-wp-bounds-outliers-huge-actors
 */
/**
 * @begin check-wp-bounds-outliers-huge-actors
 * @summary Scans loaded actors whose AABB dimensions exceed 10000cm, flagging candidates for splitting or runtime grid promotion.
 * @topic CodeMode
 */
UWorld World = CodeMode::GetWorld();
if (World == nullptr)
{
	Throw("No active world bound for World Partition bounds outlier check.");
}

const float64 MaxExtentThresholdCm = 5000.0;
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray HugeActors;
for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	FVector Origin;
	FVector Extent;
	Actor.GetActorBounds(false, Origin, Extent);
	float64 MaxAxis = FMath::Max(Extent.X, FMath::Max(Extent.Y, Extent.Z));
	if (MaxAxis > MaxExtentThresholdCm)
	{
		FJsonObject Entry;
		Entry.SetStringField("label", Actor.GetActorNameOrLabel());
		Entry.SetStringField("className", Actor.GetClass().GetName().ToString());
		Entry.SetNumberField("maxExtentCm", MaxAxis);
		HugeActors.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", World.GetName().ToString());
Report.SetNumberField("scannedActors", AllActors.Num());
Report.SetNumberField("hugeActorCount", HugeActors.Num());
Report.SetArrayField("hugeActors", HugeActors);

UE_LOGFMT(LogAngelscript, Log, "Checked {} actors for oversized bounds (>100m): {} outliers.", AllActors.Num(), HugeActors.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
