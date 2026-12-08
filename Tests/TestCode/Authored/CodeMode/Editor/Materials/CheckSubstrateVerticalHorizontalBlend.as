/**
 * @version v1
 * @summary Audits Substrate material expression graphs for deeply nested vertical layering and horizontal mixing topologies that spike VGPR pressure.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * check-substrate-vertical-horizontal-blend
 */
/**
 * @begin check-substrate-vertical-horizontal-blend
 * @summary Walks UMaterial Substrate operator trees via MaterialAudit::AnalyzeSubstrateTopology and flags nesting depths greater than 3.
 * @topic CodeMode
 */
int32 MaxOperatorDepthBudget = 3;
TArray<FAssetData> Materials;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("Material")), Materials);

FJsonArray DeepTopologyMaterials;
int32 InspectedCount = 0;

for (int32 Index = 0; Index < Materials.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", Materials[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UMaterial Material = Cast<UMaterial>(Materials[Index].GetAsset());
	if (Material == nullptr)
	{
		continue;
	}

	FSubstrateTopologyReport Topology = MaterialAudit::AnalyzeSubstrateTopology(Material);
	if (Topology.TotalOperatorNodes <= 0)
	{
		continue;
	}

	InspectedCount += 1;
	if (Topology.MaxOperatorDepth > MaxOperatorDepthBudget || Topology.VerticalLayeringCount > 2)
	{
		FJsonObject Entry;
		Entry.SetStringField("materialPath", Material.GetPathName());
		Entry.SetNumberField("maxOperatorDepth", Topology.MaxOperatorDepth);
		Entry.SetNumberField("verticalLayeringCount", Topology.VerticalLayeringCount);
		Entry.SetNumberField("horizontalMixingCount", Topology.HorizontalMixingCount);
		Entry.SetNumberField("totalOperatorNodes", Topology.TotalOperatorNodes);
		DeepTopologyMaterials.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedSubstrateGraphs", InspectedCount);
Report.SetNumberField("maxOperatorDepthBudget", MaxOperatorDepthBudget);
Report.SetNumberField("deepTopologyCount", DeepTopologyMaterials.Num());
Report.SetArrayField("deepTopologyMaterials", DeepTopologyMaterials);

if (DeepTopologyMaterials.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} Substrate materials with deep vertical layering or horizontal blending trees.", DeepTopologyMaterials.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} Substrate operator graphs stayed within the depth-{} topology budget.", InspectedCount, MaxOperatorDepthBudget);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
