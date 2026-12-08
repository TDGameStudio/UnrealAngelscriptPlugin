/**
 * @version v1
 * @summary Detects UK2Node_DynamicCast nodes that leave the Cast Failed exec pin unconnected in gameplay graphs.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * detect-unchecked-cast-failure-paths
 */
/**
 * @begin detect-unchecked-cast-failure-paths
 * @summary Inspects impure DynamicCast nodes across gameplay Blueprints and reports casts with unhandled Cast Failed execution pins.
 * @topic CodeMode
 */
TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Gameplay"), BlueprintAssets, true);

FJsonArray UncheckedCasts;
int32 AuditedBlueprints = 0;
int32 ImpureCastCount = 0;

for (int32 Index = 0; Index < BlueprintAssets.Num(); ++Index)
{
	FAssetData Asset = BlueprintAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	AuditedBlueprints += 1;
	FString PackagePath = FString::Format("{}", Asset.PackageName);
	TArray<FBlueprintNodeInfo> Nodes = BlueprintAudit::GetAllNodes(PackagePath);

	for (int32 NodeIdx = 0; NodeIdx < Nodes.Num(); ++NodeIdx)
	{
		FBlueprintNodeInfo Node = Nodes[NodeIdx];
		if (Node.NodeClass != "K2Node_DynamicCast" || Node.bIsPure)
		{
			continue;
		}

		ImpureCastCount += 1;
		bool bCastFailedConnected = BlueprintAudit::IsPinConnected(PackagePath, Node.NodeGuid, "CastFailed");
		if (bCastFailedConnected)
		{
			continue;
		}

		FJsonObject Entry;
		Entry.SetStringField("package", PackagePath);
		Entry.SetStringField("graph", Node.GraphName);
		Entry.SetStringField("targetClass", Node.CastTargetClassName);
		Entry.SetStringField("nodeTitle", Node.NodeTitle);
		UncheckedCasts.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedBlueprints", AuditedBlueprints);
Report.SetNumberField("impureCastCount", ImpureCastCount);
Report.SetNumberField("uncheckedCastFailedCount", UncheckedCasts.Num());
Report.SetArrayField("uncheckedCasts", UncheckedCasts);

UE_LOGFMT(LogAngelscript, Log, "Audited {} impure DynamicCast nodes across {} Blueprints: {} leave Cast Failed unconnected.", ImpureCastCount, AuditedBlueprints, UncheckedCasts.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
