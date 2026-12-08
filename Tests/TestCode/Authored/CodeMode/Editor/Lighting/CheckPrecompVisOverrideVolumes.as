/**
 * @version v1
 * @summary Audits PrecomputedVisibilityOverrideVolume actors for empty override lists, stale null references, and conflicting visibility rules.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 * @topic Cap:LightingBake
 *
 * check-precomp-vis-override-volumes
 */
/**
 * @begin check-precomp-vis-override-volumes
 * @summary Inspects OverrideVisibleActors and OverrideInvisibleActors arrays on every PrecomputedVisibilityOverrideVolume to detect dead or contradictory rules.
 * @topic CodeMode
 */
TArray<APrecomputedVisibilityOverrideVolume> OverrideVolumes;
GetAllActorsOfClass(OverrideVolumes);

int32 EmptyVolumeCount = 0;
int32 StaleReferenceCount = 0;
int32 ConflictCount = 0;
FJsonArray VolumeDiagnostics;

for (int32 Index = 0; Index < OverrideVolumes.Num(); ++Index)
{
	APrecomputedVisibilityOverrideVolume Vol = OverrideVolumes[Index];
	if (Vol == nullptr)
	{
		continue;
	}

	TArray<FString> VisiblePaths;
	TArray<FString> InvisiblePaths;
	Reflection::GetEditorObjectArrayPaths(Vol, "OverrideVisibleActors", VisiblePaths);
	Reflection::GetEditorObjectArrayPaths(Vol, "OverrideInvisibleActors", InvisiblePaths);

	int32 LocalNulls = 0;
	TSet<FString> VisibleSet;
	for (int32 VisIdx = 0; VisIdx < VisiblePaths.Num(); ++VisIdx)
	{
		if (VisiblePaths[VisIdx].IsEmpty() || VisiblePaths[VisIdx] == "None")
		{
			LocalNulls += 1;
		}
		else
		{
			VisibleSet.Add(VisiblePaths[VisIdx]);
		}
	}

	int32 LocalConflicts = 0;
	for (int32 InvIdx = 0; InvIdx < InvisiblePaths.Num(); ++InvIdx)
	{
		if (InvisiblePaths[InvIdx].IsEmpty() || InvisiblePaths[InvIdx] == "None")
		{
			LocalNulls += 1;
		}
		else if (VisibleSet.Contains(InvisiblePaths[InvIdx]))
		{
			LocalConflicts += 1;
		}
	}

	bool bEmpty = VisiblePaths.Num() == 0 && InvisiblePaths.Num() == 0;
	if (bEmpty)
	{
		EmptyVolumeCount += 1;
	}
	StaleReferenceCount += LocalNulls;
	ConflictCount += LocalConflicts;

	if (bEmpty || LocalNulls > 0 || LocalConflicts > 0)
	{
		FJsonObject Diag;
		Diag.SetStringField("volume", Vol.GetActorNameOrLabel());
		Diag.SetBoolField("empty", bEmpty);
		Diag.SetNumberField("staleNullReferences", LocalNulls);
		Diag.SetNumberField("conflictingActors", LocalConflicts);
		VolumeDiagnostics.AddObject(Diag);
	}
}

UE_LOGFMT(LogAngelscript, Log, "Audited {} PrecomputedVisibilityOverrideVolumes: {} empty, {} stale refs, {} conflicts.", OverrideVolumes.Num(), EmptyVolumeCount, StaleReferenceCount, ConflictCount);

FJsonObject Report;
Report.SetNumberField("overrideVolumeCount", OverrideVolumes.Num());
Report.SetNumberField("emptyVolumeCount", EmptyVolumeCount);
Report.SetNumberField("staleReferenceCount", StaleReferenceCount);
Report.SetNumberField("conflictCount", ConflictCount);
Report.SetArrayField("diagnostics", VolumeDiagnostics);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
