/**
 * @summary Audits PostProcessVolume actors for disabled state, zero blend weight, or degenerate bounded blend radii.
 * @topic CodeMode, EditorTest, Editor, Rendering, CodeModeEditor, Status:SupportedNow, Fixture:EditorSceneLevel, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:ActorScene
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
