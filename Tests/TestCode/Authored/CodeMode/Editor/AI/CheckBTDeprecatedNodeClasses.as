/**
 * @version v1
 * @summary Scans all UBehaviorTree assets for deprecated UBTTaskNode, UBTDecorator, and UBTService classes or legacy folder references.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:BehaviorTreeInspect
 *
 * check-bt-deprecated-node-classes
 */
/**
 * @begin check-bt-deprecated-node-classes
 * @summary Enumerates runtime UBTNode instances inside every UBehaviorTree and flags classes marked CLASS_Deprecated, named _DEPRECATED, or residing under /Game/Deprecated.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray DeprecatedUsages;
TMap<FString, int32> UsageCountByClass;
int32 ScannedTrees = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (Assets[Index].AssetClassPath.AssetName != FName("BehaviorTree"))
	{
		continue;
	}

	UBehaviorTree Tree = Cast<UBehaviorTree>(Assets[Index].GetAsset());
	if (Tree == nullptr)
	{
		continue;
	}

	ScannedTrees += 1;
	TArray<UBTNode> Nodes;
	BehaviorTreeAudit::CollectAllBTNodes(Tree, Nodes);

	for (int32 NIdx = 0; NIdx < Nodes.Num(); ++NIdx)
	{
		UBTNode Node = Nodes[NIdx];
		if (Node == nullptr)
		{
			continue;
		}

		UClass NodeClass = Node.GetClass();
		FString ClassPath = NodeClass.GetPathName();
		FString ClassName = NodeClass.GetName();
		bool bFlaggedDeprecated = BehaviorTreeAudit::IsClassDeprecated(NodeClass)
			|| ClassName.Contains("DEPRECATED")
			|| ClassPath.Contains("/Deprecated/");

		if (bFlaggedDeprecated)
		{
			int32 PrevCount = 0;
			UsageCountByClass.Find(ClassPath, PrevCount);
			UsageCountByClass.Add(ClassPath, PrevCount + 1);

			FJsonObject Entry;
			Entry.SetStringField("behaviorTree", Tree.GetPathName());
			Entry.SetStringField("nodeName", Node.GetNodeName());
			Entry.SetStringField("classPath", ClassPath);
			Entry.SetStringField("nodeCategory", BehaviorTreeAudit::GetBTNodeCategory(Node));
			DeprecatedUsages.AddObject(Entry);
		}
	}
}

FJsonArray ClassHistogram;
for (auto& __Pair : UsageCountByClass)
{
	auto ClassPath = __Pair.Key;
	auto Count = __Pair.Value;
	FJsonObject Bin;
	Bin.SetStringField("classPath", ClassPath);
	Bin.SetNumberField("usageCount", Count);
	ClassHistogram.AddObject(Bin);
}

FJsonObject Report;
Report.SetNumberField("scannedBehaviorTrees", ScannedTrees);
Report.SetNumberField("deprecatedNodeUsages", DeprecatedUsages.Num());
Report.SetArrayField("classHistogram", ClassHistogram);
Report.SetArrayField("usages", DeprecatedUsages);

if (DeprecatedUsages.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} deprecated BT node usages across {} classes in {} BehaviorTrees.", DeprecatedUsages.Num(), ClassHistogram.Num(), ScannedTrees);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "No deprecated BT task, decorator, or service classes found across {} BehaviorTrees.", ScannedTrees);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
