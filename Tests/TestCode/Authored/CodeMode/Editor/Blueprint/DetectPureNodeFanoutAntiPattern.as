/**
 * @version v1
 * @summary Identifies expensive pure K2Nodes whose output pins fan out to three or more impure consumers, causing redundant re-evaluation.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * detect-pure-node-fanout-anti-pattern
 */
/**
 * @begin detect-pure-node-fanout-anti-pattern
 * @summary Audits pure UK2Node_CallFunction nodes with high outgoing pin fan-out to catch repeated execution of uncached pure expressions.
 * @topic CodeMode
 */
TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), BlueprintAssets, true);

const int32 FanoutThreshold = 3;
FJsonArray FanoutFindings;
int32 AuditedBlueprints = 0;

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
		if (!Node.bIsPure || Node.NodeClass != "K2Node_CallFunction")
		{
			continue;
		}

		if (Node.OutputDataPinLinkCount < FanoutThreshold)
		{
			continue;
		}

		bool bTrivialMath = Node.TargetMemberName.StartsWith("Conv_")
			|| Node.TargetMemberName.StartsWith("MakeVector")
			|| Node.TargetMemberName.StartsWith("BreakVector");
		if (bTrivialMath)
		{
			continue;
		}

		FJsonObject Finding;
		Finding.SetStringField("package", PackagePath);
		Finding.SetStringField("graph", Node.GraphName);
		Finding.SetStringField("function", Node.TargetMemberName);
		Finding.SetNumberField("outputPinLinkCount", Node.OutputDataPinLinkCount);
		Finding.SetNumberField("distinctImpureConsumers", Node.DistinctImpureConsumerCount);
		FanoutFindings.AddObject(Finding);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedBlueprints", AuditedBlueprints);
Report.SetNumberField("fanoutThreshold", FanoutThreshold);
Report.SetNumberField("pureFanoutFindings", FanoutFindings.Num());
Report.SetArrayField("findings", FanoutFindings);

UE_LOGFMT(LogAngelscript, Log, "Audited {} Blueprints and detected {} pure-node fan-out anti-patterns (threshold >= {}).", AuditedBlueprints, FanoutFindings.Num(), FanoutThreshold);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
