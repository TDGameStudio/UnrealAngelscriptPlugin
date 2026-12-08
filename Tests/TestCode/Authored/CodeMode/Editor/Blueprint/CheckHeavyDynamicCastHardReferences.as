/**
 * @version v1
 * @summary Audits UK2Node_DynamicCast nodes targeting heavy Blueprint classes that inflate hard-reference memory chains.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-heavy-dynamic-cast-hard-references
 */
/**
 * @begin check-heavy-dynamic-cast-hard-references
 * @summary Scans Blueprint graphs for DynamicCast nodes targeting non-native Blueprint classes and measures their transitive dependency footprint.
 * @topic CodeMode
 */
FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), BlueprintAssets, true);

FJsonArray HeavyCasts;
int32 AuditedBlueprints = 0;
int32 TotalDynamicCasts = 0;
const int32 HeavyDependencyThreshold = 25;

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
		if (Node.NodeClass != "K2Node_DynamicCast")
		{
			continue;
		}

		TotalDynamicCasts += 1;
		if (Node.bCastTargetIsNativeClass)
		{
			continue;
		}

		TArray<FName> TargetDeps;
		IAssetRegistry::GetDependencies(FName(Node.CastTargetPackage), DepOptions, TargetDeps);
		if (TargetDeps.Num() < HeavyDependencyThreshold)
		{
			continue;
		}

		FJsonObject CastEntry;
		CastEntry.SetStringField("sourceBlueprint", PackagePath);
		CastEntry.SetStringField("graph", Node.GraphName);
		CastEntry.SetStringField("targetClass", Node.CastTargetClassName);
		CastEntry.SetStringField("targetPackage", Node.CastTargetPackage);
		CastEntry.SetNumberField("targetDirectDependencies", TargetDeps.Num());
		HeavyCasts.AddObject(CastEntry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedBlueprints", AuditedBlueprints);
Report.SetNumberField("totalDynamicCasts", TotalDynamicCasts);
Report.SetNumberField("heavyBlueprintCasts", HeavyCasts.Num());
Report.SetNumberField("dependencyThreshold", HeavyDependencyThreshold);
Report.SetArrayField("heavyCasts", HeavyCasts);

UE_LOGFMT(LogAngelscript, Log, "Found {} heavy Blueprint DynamicCast nodes out of {} total casts across {} Blueprints.", HeavyCasts.Num(), TotalDynamicCasts, AuditedBlueprints);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
