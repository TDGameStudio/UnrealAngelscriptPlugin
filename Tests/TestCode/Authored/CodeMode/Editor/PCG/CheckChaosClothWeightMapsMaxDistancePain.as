/**
 * @version v1
 * @summary Inspects ChaosClothAsset MaxDistance and BackstopDistance weight maps to detect completely frozen or completely unpinned cloth vertices.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:DataflowCloth
 *
 * check-chaos-cloth-weight-maps-max-distance-pain
 */
/**
 * @begin check-chaos-cloth-weight-maps-max-distance-pain
 * @summary Evaluates vertex weight map ranges on UChaosClothAsset simulation meshes to catch zeroed MaxDistance maps or missing kinematic anchors.
 * @topic CodeMode
 */
TArray<FAssetData> ClothAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), ClothAssets, true);

FJsonArray WeightMapIssues;
int32 AuditedClothAssets = 0;

for (int32 Index = 0; Index < ClothAssets.Num(); ++Index)
{
	UChaosClothAsset ClothAsset = Cast<UChaosClothAsset>(ClothAssets[Index].GetAsset());
	if (ClothAsset == nullptr)
	{
		continue;
	}

	AuditedClothAssets += 1;
	FChaosClothWeightMapAudit MapAudit = DataflowAudit::AnalyzeClothWeightMaps(ClothAsset, 0);
	bool bAllFrozen = MapAudit.ActiveDynamicVertexCount == 0;
	bool bNoKinematicPin = MapAudit.KinematicPinnedVertexCount == 0;
	bool bExtremeMaxDist = MapAudit.PeakMaxDistanceCm > 150.0f;

	if (bAllFrozen || bNoKinematicPin || bExtremeMaxDist)
	{
		FJsonObject Entry;
		Entry.SetStringField("clothAssetPath", ClothAsset.GetPathName());
		Entry.SetNumberField("totalSimVertices", MapAudit.TotalSimVertexCount);
		Entry.SetNumberField("kinematicPinnedVertices", MapAudit.KinematicPinnedVertexCount);
		Entry.SetNumberField("dynamicVertices", MapAudit.ActiveDynamicVertexCount);
		Entry.SetNumberField("peakMaxDistanceCm", MapAudit.PeakMaxDistanceCm);
		Entry.SetBoolField("hasBackstopMap", MapAudit.bHasBackstopMap);
		WeightMapIssues.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedClothAssets", AuditedClothAssets);
Report.SetNumberField("weightMapIssueCount", WeightMapIssues.Num());
Report.SetArrayField("weightMapIssues", WeightMapIssues);

UE_LOGFMT(LogAngelscript, Log, "Audited {} ChaosCloth weight maps; found {} with missing pins, frozen cloth, or extreme MaxDistance.", AuditedClothAssets, WeightMapIssues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
