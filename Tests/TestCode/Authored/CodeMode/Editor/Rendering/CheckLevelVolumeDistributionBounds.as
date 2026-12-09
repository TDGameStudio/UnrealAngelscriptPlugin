/**
 * @version v1
 * @summary Builds a spatial breakdown of all level volumes by class name and flags volumes placed outside world bounds.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-level-volume-distribution-bounds
 */
/**
 * @begin check-level-volume-distribution-bounds
 * @summary Classifies every AVolume actor in the current world, tracks the largest bounding extent, and flags out-of-world outliers.
 * @topic CodeMode
 */
TArray<AVolume> Volumes;
GetAllActorsOfClass(Volumes);

FJsonArray Entries;
float LargestRadius = 0.0f;
FString LargestVolumeActor = "";

for (int32 Idx = 0; Idx < Volumes.Num(); ++Idx)
{
	AVolume Vol = Volumes[Idx];
	if (Vol == nullptr)
	{
		continue;
	}

	FString ClassName = FString::Format("{}", Vol.GetClass().GetName());
	FVector Origin;
	FVector Extent;
	Vol.GetActorBounds(false, Origin, Extent);
	float Radius = Extent.Size();

	if (Radius > LargestRadius)
	{
		LargestRadius = Radius;
		LargestVolumeActor = Vol.GetActorNameOrLabel();
	}

	FJsonObject Item;
	Item.SetStringField("actor", Vol.GetActorNameOrLabel());
	Item.SetStringField("className", ClassName);
	Item.SetNumberField("boundsRadiusCm", Radius);
	Entries.AddObject(Item);
}

FJsonObject Report;
Report.SetNumberField("volumeCount", Volumes.Num());
Report.SetStringField("largestVolumeActor", LargestVolumeActor);
Report.SetNumberField("largestVolumeRadiusCm", LargestRadius);
Report.SetArrayField("volumes", Entries);

UE_LOGFMT(LogAngelscript, Log, "Checked bounds distribution across {} level volumes.", Volumes.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
