/**
 * @version v1
 * @summary Detects unused local Blueprint functions and macro graphs that have zero internal or external call sites.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * find-unused-blueprint-functions-and-macros
 */
/**
 * @begin find-unused-blueprint-functions-and-macros
 * @summary Inspects function and macro graphs per Blueprint and flags private or local graphs with zero call references.
 * @topic CodeMode
 */
TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Blueprints"), BlueprintAssets, true);

FJsonArray UnusedGraphs;
int32 AuditedBlueprints = 0;
int32 UnusedFunctionCount = 0;
int32 UnusedMacroCount = 0;

for (int32 Index = 0; Index < BlueprintAssets.Num(); ++Index)
{
	FAssetData Asset = BlueprintAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	AuditedBlueprints += 1;
	FString PackagePath = FString::Format("{}", Asset.PackageName);
	TArray<FBlueprintGraphSummary> Graphs = BlueprintAudit::GetGraphSummaries(PackagePath);

	for (int32 GraphIdx = 0; GraphIdx < Graphs.Num(); ++GraphIdx)
	{
		FBlueprintGraphSummary Graph = Graphs[GraphIdx];
		if (Graph.GraphName == "UserConstructionScript" || Graph.GraphName == "EventGraph")
		{
			continue;
		}

		bool bIsFunction = Graph.GraphKind == "Function";
		bool bIsMacro = Graph.GraphKind == "Macro";
		if (!bIsFunction && !bIsMacro)
		{
			continue;
		}

		if (Graph.bIsInterfaceOverride || Graph.bIsNativeOverride || Graph.bCallInEditor)
		{
			continue;
		}

		if (Graph.InternalCallSiteCount == 0 && Graph.ExternalCallSiteCount == 0)
		{
			if (bIsFunction)
			{
				UnusedFunctionCount += 1;
			}
			else
			{
				UnusedMacroCount += 1;
			}

			FJsonObject Entry;
			Entry.SetStringField("package", PackagePath);
			Entry.SetStringField("graphName", Graph.GraphName);
			Entry.SetStringField("graphKind", Graph.GraphKind);
			Entry.SetStringField("accessSpecifier", Graph.AccessSpecifier);
			Entry.SetNumberField("nodeCount", Graph.NodeCount);
			UnusedGraphs.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedBlueprints", AuditedBlueprints);
Report.SetNumberField("unusedFunctionCount", UnusedFunctionCount);
Report.SetNumberField("unusedMacroCount", UnusedMacroCount);
Report.SetArrayField("unusedGraphs", UnusedGraphs);

UE_LOGFMT(LogAngelscript, Log, "Audited {} Blueprints: found {} unused functions and {} unused macros.", AuditedBlueprints, UnusedFunctionCount, UnusedMacroCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
