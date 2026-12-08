/**
 * @version v1
 * @summary Builds a hard package import graph directly from FPackageReader import maps and runs iterative DFS to detect cyclic package load dependencies.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:PackageReader
 *
 * detect-cyclic-package-import-graphs
 */
/**
 * @begin detect-cyclic-package-import-graphs
 * @summary Uses flat intrusive adjacency arrays over FPackageReader::GetImportMap results to detect hard circular import cycles across /Game/ packages.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

TMap<FName, int32> PkgToNode;
TArray<FName> NodeToPkg;
for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FName Pkg = Assets[Index].PackageName;
	if (!PkgToNode.Contains(Pkg))
	{
		int32 NodeId = NodeToPkg.Num();
		PkgToNode.Add(Pkg, NodeId);
		NodeToPkg.Add(Pkg);
	}
}

int32 NodeCount = NodeToPkg.Num();
TArray<int32> EdgeHead;
EdgeHead.SetNum(NodeCount);
for (int32 i = 0; i < NodeCount; ++i)
{
	EdgeHead[i] = -1;
}

TArray<int32> EdgeTarget;
TArray<int32> EdgeNext;

for (int32 NodeId = 0; NodeId < NodeCount; ++NodeId)
{
	FPackageReader Reader;
	if (!Reader.OpenPackageFile(NodeToPkg[NodeId]))
	{
		continue;
	}

	TArray<FObjectImport> Imports;
	Reader.GetImportMap(Imports);
	TSet<int32> AddedTargets;

	for (int32 ImpIdx = 0; ImpIdx < Imports.Num(); ++ImpIdx)
	{
		if (!Imports[ImpIdx].OuterIndex.IsNull())
		{
			continue;
		}
		int32 TargetNode = -1;
		if (!PkgToNode.Find(Imports[ImpIdx].ObjectName, TargetNode) || TargetNode == NodeId || AddedTargets.Contains(TargetNode))
		{
			continue;
		}
		AddedTargets.Add(TargetNode);

		int32 EdgeIdx = EdgeTarget.Num();
		EdgeTarget.Add(TargetNode);
		EdgeNext.Add(EdgeHead[NodeId]);
		EdgeHead[NodeId] = EdgeIdx;
	}
}

// Color: 0 = unvisited, 1 = on active stack, 2 = finished.
TArray<int32> Color;
Color.SetNum(NodeCount);
for (int32 i = 0; i < NodeCount; ++i)
{
	Color[i] = 0;
}

TArray<int32> StackNode;
TArray<int32> StackEdge;
FJsonArray CycleEdges;

for (int32 Start = 0; Start < NodeCount; ++Start)
{
	if (Color[Start] != 0)
	{
		continue;
	}

	Color[Start] = 1;
	StackNode.Add(Start);
	StackEdge.Add(EdgeHead[Start]);

	while (StackNode.Num() > 0)
	{
		int32 TopIdx = StackNode.Num() - 1;
		int32 U = StackNode[TopIdx];
		int32 E = StackEdge[TopIdx];

		if (E == -1)
		{
			Color[U] = 2;
			StackNode.RemoveAt(TopIdx);
			StackEdge.RemoveAt(TopIdx);
			continue;
		}

		StackEdge[TopIdx] = EdgeNext[E];
		int32 V = EdgeTarget[E];
		if (Color[V] == 0)
		{
			Color[V] = 1;
			StackNode.Add(V);
			StackEdge.Add(EdgeHead[V]);
		}
		else if (Color[V] == 1 && CycleEdges.Num() < 200)
		{
			FJsonObject BackEdge;
			BackEdge.SetStringField("fromPackage", FString::Format("{}", NodeToPkg[U]));
			BackEdge.SetStringField("toPackage", FString::Format("{}", NodeToPkg[V]));
			CycleEdges.AddObject(BackEdge);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("packageNodeCount", NodeCount);
Report.SetNumberField("hardImportEdgeCount", EdgeTarget.Num());
Report.SetNumberField("cycleBackEdgeCount", CycleEdges.Num());
Report.SetArrayField("cycleBackEdges", CycleEdges);

if (CycleEdges.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} hard cyclic package import back-edges across {} packages.", CycleEdges.Num(), NodeCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Hard import graph ({} packages, {} edges) is strictly acyclic.", NodeCount, EdgeTarget.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
