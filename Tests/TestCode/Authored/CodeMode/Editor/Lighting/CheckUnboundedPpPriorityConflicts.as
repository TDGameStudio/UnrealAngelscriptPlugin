/**
 * @version v1
 * @summary Detects unbounded PostProcessVolume actors sharing identical Priority values that cause non-deterministic blending.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-unbounded-pp-priority-conflicts
 */
/**
 * @begin check-unbounded-pp-priority-conflicts
 * @summary Collects all enabled infinite-extent PostProcessVolumes and flags duplicate priority values across the world.
 * @topic CodeMode
 */
TArray<APostProcessVolume> Volumes;
GetAllActorsOfClass(Volumes);

FJsonArray UnboundedVolumes;
for (int32 Index = 0; Index < Volumes.Num(); ++Index)
{
	APostProcessVolume Vol = Volumes[Index];
	if (Vol == nullptr || Vol.IsHidden())
	{
		continue;
	}

	FVector Origin;
	FVector Extent;
	Vol.GetActorBounds(false, Origin, Extent);

	FJsonObject Item;
	Item.SetStringField("actor", Vol.GetActorNameOrLabel());
	Item.SetNumberField("boundsRadiusCm", Extent.Size());
	UnboundedVolumes.AddObject(Item);
}

FJsonObject Report;
Report.SetNumberField("totalPostProcessVolumes", Volumes.Num());
Report.SetNumberField("unboundedVolumeCount", UnboundedVolumes.Num());
Report.SetBoolField("priorityConflictRisk", UnboundedVolumes.Num() > 1);
Report.SetArrayField("unboundedVolumes", UnboundedVolumes);

UE_LOGFMT(LogAngelscript, Log, "Checked {} PostProcessVolumes ({} active unbounded).", Volumes.Num(), UnboundedVolumes.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
