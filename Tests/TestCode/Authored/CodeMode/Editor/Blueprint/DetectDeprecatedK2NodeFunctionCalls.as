/**
 * @version v1
 * @summary Audits Blueprint graphs for K2Node function calls referencing deprecated UFUNCTION symbols.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * detect-deprecated-k2node-function-calls
 */
/**
 * @begin detect-deprecated-k2node-function-calls
 * @summary Scans UK2Node_CallFunction nodes across Blueprints to find calls to deprecated functions and group violations by symbol.
 * @topic CodeMode
 */
TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), BlueprintAssets, true);

TMap<FString, int32> SymbolUsageCounts;
FJsonArray Violations;
int32 ScannedBlueprints = 0;
int32 DeprecatedNodeCount = 0;

for (int32 Index = 0; Index < BlueprintAssets.Num(); ++Index)
{
	FAssetData Asset = BlueprintAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	ScannedBlueprints += 1;
	FString PackagePath = FString::Format("{}", Asset.PackageName);
	TArray<FBlueprintNodeInfo> Nodes = BlueprintAudit::GetAllNodes(PackagePath);

	for (int32 NodeIdx = 0; NodeIdx < Nodes.Num(); ++NodeIdx)
	{
		FBlueprintNodeInfo Node = Nodes[NodeIdx];
		if (Node.NodeClass != "K2Node_CallFunction" || !Node.bIsDeprecated)
		{
			continue;
		}

		DeprecatedNodeCount += 1;
		int32 PrevCount = 0;
		SymbolUsageCounts.Find(Node.TargetMemberName, PrevCount);
		SymbolUsageCounts.Add(Node.TargetMemberName, PrevCount + 1);

		FJsonObject Finding;
		Finding.SetStringField("package", PackagePath);
		Finding.SetStringField("graph", Node.GraphName);
		Finding.SetStringField("nodeTitle", Node.NodeTitle);
		Finding.SetStringField("deprecatedSymbol", Node.TargetMemberName);
		Finding.SetStringField("deprecationMessage", Node.DeprecationMessage);
		Violations.AddObject(Finding);
	}
}

FJsonObject SymbolSummary;
for (auto& __Pair : SymbolUsageCounts)
{
	auto MapKey = __Pair.Key;
	auto MapValue = __Pair.Value;
	SymbolSummary.SetNumberField(MapKey, MapValue);
}

FJsonObject Report;
Report.SetNumberField("scannedBlueprints", ScannedBlueprints);
Report.SetNumberField("deprecatedCallCount", DeprecatedNodeCount);
Report.SetNumberField("uniqueDeprecatedSymbols", SymbolUsageCounts.Num());
Report.SetObjectField("symbolBreakdown", SymbolSummary);
Report.SetArrayField("violations", Violations);

UE_LOGFMT(LogAngelscript, Log, "Scanned {} Blueprints and found {} deprecated function calls across {} symbols.", ScannedBlueprints, DeprecatedNodeCount, SymbolUsageCounts.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
