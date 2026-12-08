/**
 * @version v1
 * @summary Audits ChaosClothAsset simulation meshes across LODs for excessive sim-vertex counts, missing proxy deformers, or unconfigured LOD transitions.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:DataflowCloth
 *
 * check-chaos-cloth-sim-mesh-triangle-bgt-and-lods
 */
/**
 * @begin check-chaos-cloth-sim-mesh-triangle-bgt-and-lods
 * @summary Scans UChaosClothAsset assets under /Game/Characters and flags simulation meshes exceeding 4000 sim vertices or missing lower simulation LODs.
 * @topic CodeMode
 */
int32 MaxSimVerticesLod0 = 4000;
int32 MinRequiredSimLods = 2;

TArray<FAssetData> ClothAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), ClothAssets, true);

FJsonArray ClothViolations;
int32 AuditedClothAssets = 0;

for (int32 Index = 0; Index < ClothAssets.Num(); ++Index)
{
	UChaosClothAsset ClothAsset = Cast<UChaosClothAsset>(ClothAssets[Index].GetAsset());
	if (ClothAsset == nullptr)
	{
		continue;
	}

	AuditedClothAssets += 1;
	FChaosClothMeshStats Stats = DataflowAudit::GetChaosClothSimMeshStats(ClothAsset);
	bool bOverSimBudget = Stats.Lod0SimVertexCount > MaxSimVerticesLod0;
	bool bMissingLods = Stats.NumSimLods < MinRequiredSimLods;
	bool bMissingProxyDeformer = !Stats.bHasValidProxyDeformer;

	if (bOverSimBudget || bMissingLods || bMissingProxyDeformer)
	{
		FJsonObject Entry;
		Entry.SetStringField("clothAssetPath", ClothAsset.GetPathName());
		Entry.SetNumberField("lod0SimVertices", Stats.Lod0SimVertexCount);
		Entry.SetNumberField("lod0SimTriangles", Stats.Lod0SimTriangleCount);
		Entry.SetNumberField("numSimLods", Stats.NumSimLods);
		Entry.SetBoolField("hasValidProxyDeformer", Stats.bHasValidProxyDeformer);
		ClothViolations.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedClothAssets", AuditedClothAssets);
Report.SetNumberField("maxSimVerticesLod0", MaxSimVerticesLod0);
Report.SetNumberField("violationCount", ClothViolations.Num());
Report.SetArrayField("violations", ClothViolations);

UE_LOGFMT(LogAngelscript, Log, "Audited {} ChaosCloth assets; {} exceed simulation vertex budgets or lack LODs.", AuditedClothAssets, ClothViolations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
