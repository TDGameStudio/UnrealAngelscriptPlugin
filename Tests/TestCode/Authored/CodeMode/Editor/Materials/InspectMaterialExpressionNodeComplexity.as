/**
 * @version v1
 * @summary Traverses material expression collections via Clang bindings to flag expensive SceneTexture, Noise, and unguarded HLSL Custom nodes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * inspect-material-expression-node-complexity
 */
/**
 * @begin inspect-material-expression-node-complexity
 * @summary Inspects UMaterial EditorOnlyData expression graphs for SceneTexture lookups, procedural Noise nodes, and custom HLSL expressions.
 * @topic CodeMode
 */
TArray<FAssetData> Materials;
IAssetRegistry::GetAssetsByPath(FName("/Game/Materials"), Materials, true);

FJsonArray ComplexGraphs;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < Materials.Num(); ++Index)
{
	UMaterial Material = Cast<UMaterial>(Materials[Index].GetAsset());
	if (Material == nullptr)
	{
		continue;
	}

	AuditedCount += 1;
	FMaterialExpressionAudit GraphAudit = MaterialAudit::InspectExpressionCollection(Material);
	bool bHasRiskNodes = GraphAudit.CustomHlslNodeCount > 0 || GraphAudit.NoiseNodeCount > 2 || GraphAudit.SceneTextureNodeCount > 1;

	if (bHasRiskNodes || GraphAudit.TotalExpressionCount > 200)
	{
		FJsonObject Entry;
		Entry.SetStringField("materialPath", Material.GetPathName());
		Entry.SetNumberField("totalExpressions", GraphAudit.TotalExpressionCount);
		Entry.SetNumberField("customHlslNodes", GraphAudit.CustomHlslNodeCount);
		Entry.SetNumberField("noiseNodes", GraphAudit.NoiseNodeCount);
		Entry.SetNumberField("sceneTextureNodes", GraphAudit.SceneTextureNodeCount);
		Entry.SetNumberField("rvtSampleNodes", GraphAudit.RuntimeVirtualTextureSampleCount);
		ComplexGraphs.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedMaterials", AuditedCount);
Report.SetNumberField("flaggedGraphs", ComplexGraphs.Num());
Report.SetArrayField("complexGraphs", ComplexGraphs);

UE_LOGFMT(LogAngelscript, Log, "Audited {} material expression graphs; flagged {} with high-cost or custom HLSL nodes.", AuditedCount, ComplexGraphs.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
