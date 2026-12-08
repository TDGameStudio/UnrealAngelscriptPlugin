/**
 * @version v1
 * @summary Audits UBlueprintFunctionLibrary BlueprintPure graphs to detect hidden side effects from non-pure calls or state mutations.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:BPGraph
 *
 * check-bfl-pure-function-side-effects
 */
/**
 * @begin check-bfl-pure-function-side-effects
 * @summary Inspects UK2Node_FunctionEntry pure flags and internal K2Node_CallFunction nodes inside BlueprintFunctionLibrary assets.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray Violations;
int32 ScannedLibraries = 0;
int32 PureFunctionsChecked = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Asset.GetAsset());
	if (BP == nullptr || BP.ParentClass == nullptr || !BP.ParentClass.IsChildOf(UBlueprintFunctionLibrary::StaticClass()))
	{
		continue;
	}

	ScannedLibraries += 1;
	TArray<FBlueprintFunctionGraphInfo> FuncGraphs;
	BlueprintAudit::GetFunctionGraphs(BP, FuncGraphs);

	for (int32 GIdx = 0; GIdx < FuncGraphs.Num(); ++GIdx)
	{
		FBlueprintFunctionGraphInfo GraphInfo = FuncGraphs[GIdx];
		if (!GraphInfo.bIsPure)
		{
			continue;
		}

		PureFunctionsChecked += 1;
		TArray<FBlueprintGraphNodeInfo> Nodes;
		BlueprintAudit::GetGraphNodes(BP, GraphInfo.GraphName, Nodes);

		int32 ImpureNodeCount = 0;
		for (int32 NIdx = 0; NIdx < Nodes.Num(); ++NIdx)
		{
			FBlueprintGraphNodeInfo Node = Nodes[NIdx];
			if (Node.bHasExecPins && Node.NodeClass != "K2Node_FunctionEntry" && Node.NodeClass != "K2Node_FunctionResult")
			{
				ImpureNodeCount += 1;
			}
		}

		if (ImpureNodeCount > 0)
		{
			FJsonObject Entry;
			Entry.SetStringField("libraryPath", BP.GetPathName());
			Entry.SetStringField("functionName", GraphInfo.GraphName.ToString());
			Entry.SetNumberField("impureNodeCount", ImpureNodeCount);
			Violations.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedLibraries", ScannedLibraries);
Report.SetNumberField("pureFunctionsChecked", PureFunctionsChecked);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} BlueprintPure library functions containing impure execution nodes across {} libraries.", Violations.Num(), ScannedLibraries);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} BlueprintPure functions across {} libraries are side-effect free.", PureFunctionsChecked, ScannedLibraries);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
