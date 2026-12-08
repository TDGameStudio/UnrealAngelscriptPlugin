/**
 * @version v1
 * @summary Audits UAssetManagerSettings PrimaryAssetTypesToScan and PrimaryAssetRules to verify chunk IDs and cook rules are explicitly assigned.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AssetRegistry
 *
 * check-primary-asset-rules-chunk-assign-coverag
 */
/**
 * @begin check-primary-asset-rules-chunk-assign-coverag
 * @summary Inspects AssetManager primary asset type rules and flags types missing explicit ChunkId assignments or CookRule policies.
 * @topic CodeMode
 */
TArray<FPrimaryAssetTypeAuditInfo> TypeInfos;
AssetManagerAudit::GetPrimaryAssetTypesToScan(TypeInfos);

FJsonArray MissingChunkTypes;
FJsonArray SummaryList;
int32 TotalManagedAssets = 0;

for (int32 i = 0; i < TypeInfos.Num(); ++i)
{
	FPrimaryAssetTypeAuditInfo Info = TypeInfos[i];
	TotalManagedAssets += Info.MatchedAssetCount;

	FJsonObject Entry;
	Entry.SetStringField("primaryAssetType", Info.PrimaryAssetType);
	Entry.SetStringField("cookRule", Info.CookRule);
	Entry.SetNumberField("chunkId", Info.ChunkId);
	Entry.SetNumberField("matchedAssetCount", Info.MatchedAssetCount);
	Entry.SetBoolField("hasBlueprintClasses", Info.bHasBlueprintClasses);
	SummaryList.AddObject(Entry);

	if (Info.ChunkId < 0 && Info.CookRule != "NeverCook")
	{
		MissingChunkTypes.AddString(Info.PrimaryAssetType);
	}
}

FJsonObject Report;
Report.SetBoolField("passed", MissingChunkTypes.Num() == 0);
Report.SetNumberField("primaryAssetTypeCount", TypeInfos.Num());
Report.SetNumberField("totalManagedAssets", TotalManagedAssets);
Report.SetNumberField("unassignedChunkTypeCount", MissingChunkTypes.Num());
Report.SetArrayField("unassignedChunkTypes", MissingChunkTypes);
Report.SetArrayField("primaryAssetTypes", SummaryList);

UE_LOGFMT(LogAngelscript, Log, "Audited {} PrimaryAssetTypes ({} assets): {} without explicit ChunkId.", TypeInfos.Num(), TotalManagedAssets, MissingChunkTypes.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
