/**
 * @summary Audits replicated Actor Blueprint CDOs for oversized NetCullDistanceSquared values or unexpected bAlwaysRelevant flags.
 * @topic CodeMode, EditorHost, Editor, Blueprint, CodeModeEditor, Status:SupportedNow, Fixture:EditorAssetSandbox, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:BlueprintClass
 */

/**
 * @begin check-blueprint-cdo-net-cull-distance
 * @summary Inspects replicated Actor Blueprint CDOs to flag bAlwaysRelevant or NetCullDistanceSquared values exceeding the 250-meter relevancy cap.
 * @topic CodeMode
 */
const float32 MaxCullDistanceCm = 25000.0f;
const float32 MaxCullDistSq = MaxCullDistanceCm * MaxCullDistanceCm;

TArray<UObject> ActorCDOs;
IAssetRegistry::GetBlueprintCDOsByParentClass(AActor::StaticClass(), ActorCDOs);

FJsonArray FlaggedActors;
int32 AlwaysRelevantCount = 0;
int32 OversizedCullCount = 0;

for (int32 Index = 0; Index < ActorCDOs.Num(); ++Index)
{
	AActor ActorCDO = Cast<AActor>(ActorCDOs[Index]);
	if (ActorCDO == nullptr || !ActorCDO.GetIsReplicated())
	{
		continue;
	}

	float32 CullDistSq = ActorCDO.GetNetCullDistanceSquared();
	bool bAlwaysRelevant = (CullDistSq <= 0.0f);
	bool bOversized = CullDistSq > MaxCullDistSq;

	if (bAlwaysRelevant)
	{
		AlwaysRelevantCount += 1;
	}
	if (bOversized)
	{
		OversizedCullCount += 1;
	}

	if (bAlwaysRelevant || bOversized)
	{
		FJsonObject Entry;
		Entry.SetStringField("classPath", ActorCDO.GetClass().GetPathName());
		Entry.SetBoolField("alwaysRelevant", bAlwaysRelevant);
		Entry.SetNumberField("netCullDistanceCm", FMath::Sqrt(CullDistSq));
		FlaggedActors.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedCDOs", ActorCDOs.Num());
Report.SetNumberField("alwaysRelevantCount", AlwaysRelevantCount);
Report.SetNumberField("oversizedCullCount", OversizedCullCount);
Report.SetArrayField("flaggedActors", FlaggedActors);

UE_LOGFMT(LogAngelscript, Log, "Relevancy audit complete: {} always-relevant and {} oversized NetCullDistance Blueprint CDOs.", AlwaysRelevantCount, OversizedCullCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
