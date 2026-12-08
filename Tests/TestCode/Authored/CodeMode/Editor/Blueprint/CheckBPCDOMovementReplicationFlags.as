/**
 * @version v1
 * @summary Audits APawn Blueprint CDOs for inconsistent bReplicateMovement, bReplicates, and NetPriority replication defaults.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BlueprintClass
 *
 * check-bpcdo-movement-replication-flags
 */
/**
 * @begin check-bpcdo-movement-replication-flags
 * @summary Inspects APawn Blueprint CDOs to flag classes enabling bReplicateMovement without bReplicates or setting extreme NetPriority values.
 * @topic CodeMode
 */
TArray<UObject> PawnCDOs;
IAssetRegistry::GetBlueprintCDOsByParentClass(APawn::StaticClass(), PawnCDOs);

FJsonArray Anomalies;

for (int32 Index = 0; Index < PawnCDOs.Num(); ++Index)
{
	APawn PawnCDO = Cast<APawn>(PawnCDOs[Index]);
	if (PawnCDO == nullptr)
	{
		continue;
	}

	bool bReplicates = PawnCDO.GetIsReplicated();
	bool bReplicateMove = PawnCDO.IsReplicatingMovement();
	float32 NetPriority = PawnCDO.NetPriority;

	bool bMoveWithoutActorRep = bReplicateMove && !bReplicates;
	bool bExtremePriority = bReplicates && (NetPriority < 0.5f || NetPriority > 5.0f);

	if (bMoveWithoutActorRep || bExtremePriority)
	{
		FJsonObject Entry;
		Entry.SetStringField("classPath", PawnCDO.GetClass().GetPathName());
		Entry.SetBoolField("replicates", bReplicates);
		Entry.SetBoolField("replicateMovement", bReplicateMove);
		Entry.SetNumberField("netPriority", NetPriority);
		Anomalies.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedPawnCDOs", PawnCDOs.Num());
Report.SetNumberField("anomalyCount", Anomalies.Num());
Report.SetArrayField("anomalies", Anomalies);

UE_LOGFMT(LogAngelscript, Log, "Audited {} Pawn Blueprint CDOs and found {} movement replication anomalies.", PawnCDOs.Num(), Anomalies.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
