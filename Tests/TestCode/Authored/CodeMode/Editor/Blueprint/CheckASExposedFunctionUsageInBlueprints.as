/**
 * @version v1
 * @summary Builds a Blueprint call-frequency index of AngelScript-exposed UFUNCTION nodes across project Blueprint graphs.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-as-exposed-function-usage-in-blueprints
 */
/**
 * @begin check-as-exposed-function-usage-in-blueprints
 * @summary Scans Blueprint K2Node_CallFunction nodes via BlueprintAudit::GetAllNodes to rank most-called AngelScript functions.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(n"/Game", Assets, true);

TMap<FString, int32> ASFunctionCallCounts;
int32 ScannedBlueprints = 0;
int32 TotalASCalls = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != n"Blueprint")
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Asset.GetAsset());
	if (BP == nullptr)
	{
		continue;
	}

	ScannedBlueprints += 1;
	TArray<FBlueprintGraphNodeInfo> Nodes;
	BlueprintAudit::GetAllNodes(BP, Nodes);

	for (int32 NIdx = 0; NIdx < Nodes.Num(); ++NIdx)
	{
		FBlueprintGraphNodeInfo Node = Nodes[NIdx];
		if (Node.NodeClass != "K2Node_CallFunction")
		{
			continue;
		}

		if (Node.MemberParentPath.StartsWith("/Script/Angelscript"))
		{
			FString Key = Node.MemberParentName + "::" + Node.MemberName;
			int32 Existing = 0;
			ASFunctionCallCounts.Find(Key, Existing);
			ASFunctionCallCounts.Add(Key, Existing + 1);
			TotalASCalls += 1;
		}
	}
}

FJsonArray FunctionUsage;
for (auto MapKey, auto MapValue : ASFunctionCallCounts)
{
	FJsonObject Entry;
	Entry.SetStringField("functionSignature", MapKey);
	Entry.SetNumberField("blueprintCallSites", MapValue);
	FunctionUsage.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("scannedBlueprints", ScannedBlueprints);
Report.SetNumberField("distinctASFunctionsCalled", ASFunctionCallCounts.Num());
Report.SetNumberField("totalASFunctionCallSites", TotalASCalls);
Report.SetArrayField("functionUsage", FunctionUsage);

Log(f"Indexed {TotalASCalls} Blueprint call sites targeting {ASFunctionCallCounts.Num()} distinct AngelScript functions.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
