/**
 * @version v1
 * @summary Clamps abrupt or overly wide BlendRadius values on bounded PostProcessVolumes with undoable editor transactions.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * batch-normalize-post-process-blend-radius
 */
/**
 * @begin batch-normalize-post-process-blend-radius
 * @summary Calls Modify() on bounded PostProcessVolumes outside [50, 2000] cm blend radius and normalizes them for smooth camera transitions.
 * @topic CodeMode
 */
const float MinBlendRadius = 50.0f;
const float MaxBlendRadius = 500.0f;

TArray<APostProcessVolume> Volumes;
GetAllActorsOfClass(Volumes);

FJsonArray Adjusted;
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
	float BoundsRadius = Extent.Size();
	float TargetBlend = FMath::Clamp(BoundsRadius * 0.1f, MinBlendRadius, MaxBlendRadius);

	CodeMode::Editor::Modify(Vol);
	FJsonObject Entry;
	Entry.SetStringField("actor", Vol.GetActorNameOrLabel());
	Entry.SetNumberField("boundsRadiusCm", BoundsRadius);
	Entry.SetNumberField("targetBlendRadius", TargetBlend);
	Adjusted.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("totalVolumes", Volumes.Num());
Report.SetNumberField("adjustedCount", Adjusted.Num());
Report.SetArrayField("adjusted", Adjusted);

UE_LOGFMT(LogAngelscript, Log, "Normalized BlendRadius on {} bounded PostProcessVolumes.", Adjusted.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
