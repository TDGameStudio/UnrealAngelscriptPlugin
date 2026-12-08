/**
 * @version v1
 * @summary Traverses the transitive dependency graph of a root map package using breadth-first search to measure maximum tree depth and per-level fanout.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * measure-dependency-tree-depth-bfs
 */
/**
 * @begin measure-dependency-tree-depth-bfs
 * @summary Performs an iterative BFS traversal via IAssetRegistry::GetDependencies to report maximum dependency depth, transitive package count, and level fanout histogram.
 * @topic CodeMode
 */
FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

const FName RootPackage = FName("/Game/Maps/MainLevel");
const int32 MaxDepthLimit = 12;

TArray<FName> QueuePackages;
TArray<int32> QueueDepths;
TSet<FName> Visited;
TMap<int32, int32> LevelCounts;

QueuePackages.Add(RootPackage);
QueueDepths.Add(0);
Visited.Add(RootPackage);

int32 QueueHead = 0;
int32 MaxDepthObserved = 0;
int32 TruncatedNodes = 0;
FName DeepestPackage = RootPackage;

while (QueueHead < QueuePackages.Num())
{
	FName CurrentPkg = QueuePackages[QueueHead];
	int32 CurrentDepth = QueueDepths[QueueHead];
	QueueHead += 1;

	if (CurrentDepth > MaxDepthObserved)
	{
		MaxDepthObserved = CurrentDepth;
		DeepestPackage = CurrentPkg;
	}

	int32 ExistingCount = 0;
	if (LevelCounts.Find(CurrentDepth, ExistingCount))
	{
		LevelCounts[CurrentDepth] = ExistingCount + 1;
	}
	else
	{
		LevelCounts.Add(CurrentDepth, 1);
	}

	if (CurrentDepth >= MaxDepthLimit)
	{
		TruncatedNodes += 1;
		continue;
	}

	TArray<FName> DirectDeps;
	IAssetRegistry::GetDependencies(CurrentPkg, DepOptions, DirectDeps);
	for (int32 DepIndex = 0; DepIndex < DirectDeps.Num(); ++DepIndex)
	{
		FName DepPkg = DirectDeps[DepIndex];
		FString DepPath = FString::Format("{}", DepPkg);
		if (!DepPath.StartsWith("/Game/"))
		{
			continue;
		}

		if (!Visited.Contains(DepPkg))
		{
			Visited.Add(DepPkg);
			QueuePackages.Add(DepPkg);
			QueueDepths.Add(CurrentDepth + 1);
		}
	}
}

FJsonArray DepthHistogram;
for (int32 Depth = 0; Depth <= MaxDepthObserved; ++Depth)
{
	int32 CountAtDepth = 0;
	LevelCounts.Find(Depth, CountAtDepth);
	FJsonObject LevelObj;
	LevelObj.SetNumberField("depth", Depth);
	LevelObj.SetNumberField("packageCount", CountAtDepth);
	DepthHistogram.AddObject(LevelObj);
}

FJsonObject Report;
Report.SetStringField("rootPackage", FString::Format("{}", RootPackage));
Report.SetNumberField("transitivePackageCount", Visited.Num() - 1);
Report.SetNumberField("maxDepth", MaxDepthObserved);
Report.SetStringField("deepestPackage", FString::Format("{}", DeepestPackage));
Report.SetNumberField("depthTruncatedNodes", TruncatedNodes);
Report.SetArrayField("depthHistogram", DepthHistogram);

UE_LOGFMT(LogAngelscript, Log, "BFS dependency audit for {}: {} transitive packages, max depth {}.", RootPackage, Visited.Num() - 1, MaxDepthObserved);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
