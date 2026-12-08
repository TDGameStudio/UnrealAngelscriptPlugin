/**
 * @version v1
 * @summary Detects Blueprint graph nodes still invoking deprecated AngelScript or C++ functions across the content folder.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-deprecated-as-function-calls-in-bp
 */
/**
 * @begin check-deprecated-as-function-calls-in-bp
 * @summary Inspects BlueprintAudit::GetAllNodes across /Game/ Blueprints and reports every call node flagged as deprecated.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray DeprecatedCallSites;
int32 ScannedBlueprints = 0;
int32 AffectedBlueprints = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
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

	bool bBlueprintHasDeprecated = false;
	for (int32 NIdx = 0; NIdx < Nodes.Num(); ++NIdx)
	{
		FBlueprintGraphNodeInfo Node = Nodes[NIdx];
		if (!Node.bIsDeprecated)
		{
			continue;
		}

		bBlueprintHasDeprecated = true;
		FJsonObject CallSite;
		CallSite.SetStringField("blueprintPath", Asset.PackageName.ToString());
		CallSite.SetStringField("graphName", Node.GraphName);
		CallSite.SetStringField("memberParent", Node.MemberParentName);
		CallSite.SetStringField("memberName", Node.MemberName);
		CallSite.SetStringField("deprecationMessage", Node.DeprecationMessage);
		DeprecatedCallSites.AddObject(CallSite);
	}

	if (bBlueprintHasDeprecated)
	{
		AffectedBlueprints += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("scannedBlueprints", ScannedBlueprints);
Report.SetNumberField("affectedBlueprintCount", AffectedBlueprints);
Report.SetNumberField("deprecatedCallSiteCount", DeprecatedCallSites.Num());
Report.SetArrayField("deprecatedCallSites", DeprecatedCallSites);

if (DeprecatedCallSites.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} deprecated function call nodes across {} Blueprints.", DeprecatedCallSites.Num(), AffectedBlueprints);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Zero deprecated function calls found across {} scanned Blueprints.", ScannedBlueprints);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
