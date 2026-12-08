/**
 * @version v1
 * @summary Discover all Blueprint CDOs derived from APawn via IAssetRegistry::GetBlueprintCDOsByParentClass and audit default tick and replication settings.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * discover-blueprint-cdos-by-actor-parent
 */
/**
 * @begin discover-blueprint-cdos-by-actor-parent
 * @summary Query APawn Blueprint CDOs and report their class paths, replication flags, and PrimaryActorTick enabled defaults.
 * @topic CodeMode
 */
TArray<UObject> PawnCDOs;
IAssetRegistry::GetBlueprintCDOsByParentClass(APawn::StaticClass(), PawnCDOs);

FJsonArray AuditedPawns;
int32 TickingByDefaultCount = 0;
int32 ReplicatedCount = 0;

for (int32 Index = 0; Index < PawnCDOs.Num(); ++Index)
{
	APawn PawnCDO = Cast<APawn>(PawnCDOs[Index]);
	if (PawnCDO == nullptr)
	{
		continue;
	}

	bool bStartTick = PawnCDO.IsActorTickEnabled();
	bool bReplicates = PawnCDO.GetIsReplicated();
	if (bStartTick)
	{
		TickingByDefaultCount += 1;
	}
	if (bReplicates)
	{
		ReplicatedCount += 1;
	}

	FJsonObject Item;
	Item.SetStringField("classPath", PawnCDO.GetClass().GetPathName());
	Item.SetBoolField("startWithTickEnabled", bStartTick);
	Item.SetBoolField("replicates", bReplicates);
	Item.SetStringField("className", PawnCDO.GetClass().GetName().ToString());
	AuditedPawns.AddObject(Item);
}

FJsonObject Report;
Report.SetNumberField("pawnBlueprintCount", AuditedPawns.Num());
Report.SetNumberField("tickingByDefaultCount", TickingByDefaultCount);
Report.SetNumberField("replicatedCount", ReplicatedCount);
Report.SetArrayField("pawns", AuditedPawns);

UE_LOGFMT(LogAngelscript, Log, "Audited {} APawn Blueprint CDOs ({} ticking by default, {} replicated).", AuditedPawns.Num(), TickingByDefaultCount, ReplicatedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
