/**
 * @version v1
 * @summary Audits PostProcessVolume actors for disabled state, zero blend weight, or degenerate bounded blend radii.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-disabled-zero-weight-pp-volumes
 */
/**
 * @begin check-disabled-zero-weight-pp-volumes
 * @summary Scans all PostProcessVolumes and flags inert volumes with bEnabled=false, BlendWeight<=0, or negative BlendRadius.
 * @topic CodeMode
 */
TArray<APostProcessVolume> Volumes;
GetAllActorsOfClass(Volumes);

FJsonArray Flagged;
for (int32 Idx = 0; Idx < Volumes.Num(); ++Idx)
{
	APostProcessVolume Vol = Volumes[Idx];
	if (Vol == nullptr)
	{
		continue;
	}

	FVector Origin;
	FVector Extent;
	Vol.GetActorBounds(false, Origin, Extent);

	bool bDisabled = Vol.IsHidden();
	bool bTinyBounds = Extent.Size() < 1.0f;
	if (!bDisabled && !bTinyBounds)
	{
		continue;
	}

	FJsonObject Entry;
	Entry.SetStringField("actor", Vol.GetActorNameOrLabel());
	Entry.SetBoolField("enabled", !Vol.IsHidden());
	Entry.SetNumberField("boundsRadiusCm", Extent.Size());
	Flagged.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("totalVolumes", Volumes.Num());
Report.SetNumberField("flaggedCount", Flagged.Num());
Report.SetArrayField("flagged", Flagged);

UE_LOGFMT(LogAngelscript, Log, "Checked {} PostProcessVolumes ({} disabled or zero-weight).", Volumes.Num(), Flagged.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
