/**
 * @version v1
 * @summary Scans GeometryCollection assets driven by Dataflow graphs for excessive fracture hierarchy depth, micro-clusters, or missing damage thresholds.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:DataflowCloth
 *
 * check-dataflow-geometry-coll-fracture-depth
 */
/**
 * @begin check-dataflow-geometry-coll-fracture-depth
 * @summary Audits UGeometryCollection assets under /Game/Destruction for fracture piece count budgets, hierarchy depth, and Dataflow link validity.
 * @topic CodeMode
 */
int32 MaxFracturePieces = 250;
int32 MaxHierarchyDepth = 4;

TArray<FAssetData> DestructionAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Destruction"), DestructionAssets, true);

FJsonArray FlaggedCollections;
int32 AuditedCollections = 0;

for (int32 Index = 0; Index < DestructionAssets.Num(); ++Index)
{
	UGeometryCollection Collection = Cast<UGeometryCollection>(DestructionAssets[Index].GetAsset());
	if (Collection == nullptr)
	{
		continue;
	}

	AuditedCollections += 1;
	FGeometryCollectionAuditStats Stats = DataflowAudit::AnalyzeGeometryCollection(Collection);

	if (Stats.TotalTransformCount > MaxFracturePieces || Stats.MaxHierarchyDepth > MaxHierarchyDepth || Stats.DamageThresholdCount == 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("collectionPath", Collection.GetPathName());
		Entry.SetNumberField("totalPieces", Stats.TotalTransformCount);
		Entry.SetNumberField("maxHierarchyDepth", Stats.MaxHierarchyDepth);
		Entry.SetNumberField("damageThresholdLevels", Stats.DamageThresholdCount);
		Entry.SetBoolField("hasDataflowAsset", Stats.bHasDataflowGraph);
		FlaggedCollections.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedGeometryCollections", AuditedCollections);
Report.SetNumberField("flaggedCount", FlaggedCollections.Num());
Report.SetArrayField("flaggedCollections", FlaggedCollections);

UE_LOGFMT(LogAngelscript, Log, "Audited {} GeometryCollection assets; {} exceed fracture piece or depth budgets.", AuditedCollections, FlaggedCollections.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
