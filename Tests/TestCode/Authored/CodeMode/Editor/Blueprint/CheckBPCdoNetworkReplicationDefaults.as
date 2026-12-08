/**
 * @version v1
 * @summary Audits Actor Blueprint CDO network replication frequency and net cull distance defaults.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-bp-cdo-network-replication-defaults
 */
/**
 * @begin check-bp-cdo-network-replication-defaults
 * @summary Inspects replicated Actor Blueprint CDOs for excessive NetUpdateFrequency or oversized NetCullDistanceSquared settings.
 * @topic CodeMode
 */
TArray<UObject> BlueprintCDOs;
IAssetRegistry::GetBlueprintCDOsByParentClass(AActor::StaticClass(), BlueprintCDOs);

const float32 HighNetFreqThreshold = 60.0f;
const float32 MaxCullDistSqThreshold = 900000000.0f;
FJsonArray NetWarnings;
int32 AuditedCDOs = 0;
int32 ReplicatedCDOs = 0;

for (int32 Index = 0; Index < BlueprintCDOs.Num(); ++Index)
{
	AActor ActorCDO = Cast<AActor>(BlueprintCDOs[Index]);
	if (ActorCDO == nullptr)
	{
		continue;
	}

	AuditedCDOs += 1;
	if (!ActorCDO.GetIsReplicated())
	{
		continue;
	}

	ReplicatedCDOs += 1;
	float32 UpdateFreq = ActorCDO.GetNetUpdateFrequency();
	float32 CullDistSq = ActorCDO.GetNetCullDistanceSquared();
	bool bHighFreq = UpdateFreq > HighNetFreqThreshold;
	bool bHugeCull = CullDistSq > MaxCullDistSqThreshold || (CullDistSq <= 0.0f);

	if (bHighFreq || bHugeCull)
	{
		FJsonObject Entry;
		Entry.SetStringField("classPath", ActorCDO.GetClass().GetPathName());
		Entry.SetNumberField("netUpdateFrequency", UpdateFreq);
		Entry.SetNumberField("netCullDistanceSquared", CullDistSq);
		Entry.SetBoolField("alwaysRelevant", (CullDistSq <= 0.0f));
		Entry.SetBoolField("highFrequencyFlag", bHighFreq);
		NetWarnings.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedActorCDOs", AuditedCDOs);
Report.SetNumberField("replicatedActorCDOs", ReplicatedCDOs);
Report.SetNumberField("networkDefaultWarnings", NetWarnings.Num());
Report.SetArrayField("warnings", NetWarnings);

UE_LOGFMT(LogAngelscript, Log, "Audited {} replicated Actor Blueprint CDOs out of {}: flagged {} bandwidth/relevancy risks.", ReplicatedCDOs, AuditedCDOs, NetWarnings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
