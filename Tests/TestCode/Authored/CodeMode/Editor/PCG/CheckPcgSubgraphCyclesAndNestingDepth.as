/**
 * @version v1
 * @summary Traverses PCG subgraph and loop references via iterative DFS with flat arrays to detect recursion cycles and excessive nesting depth.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:PCGGraph
 *
 * check-pcg-subgraph-cycles-and-nesting-depth
 */
/**
 * @begin check-pcg-subgraph-cycles-and-nesting-depth
 * @summary Walks UPCGSubgraphNode dependencies across /Game/PCG using flat stacks to flag cyclic subgraph references and depth above 5.
 * @topic CodeMode
 */
int32 MaxSubgraphDepth = 5;

TArray<FAssetData> PcgAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/PCG"), PcgAssets, true);

FJsonArray CycleFindings;
FJsonArray DeepNestingFindings;
int32 AuditedGraphs = 0;

for (int32 Index = 0; Index < PcgAssets.Num(); ++Index)
{
	UPCGGraph RootGraph = Cast<UPCGGraph>(PcgAssets[Index].GetAsset());
	if (RootGraph == nullptr)
	{
		continue;
	}

	AuditedGraphs += 1;
	TArray<UPCGGraph> StackGraphs;
	TArray<int32> StackDepths;
	TArray<FString> StackTrail;
	StackGraphs.Add(RootGraph);
	StackDepths.Add(0);
	StackTrail.Add(RootGraph.GetPathName());

	bool bCycleFound = false;
	int32 PeakDepth = 0;

	while (StackGraphs.Num() > 0)
	{
		int32 LastIdx = StackGraphs.Num() - 1;
		UPCGGraph Current = StackGraphs[LastIdx];
		int32 CurrentDepth = StackDepths[LastIdx];
		FString CurrentTrail = StackTrail[LastIdx];
		StackGraphs.RemoveAt(LastIdx);
		StackDepths.RemoveAt(LastIdx);
		StackTrail.RemoveAt(LastIdx);

		if (CurrentDepth > PeakDepth)
		{
			PeakDepth = CurrentDepth;
		}

		TArray<UPCGGraph> ChildSubgraphs = PcgAudit::GetDirectSubgraphReferences(Current);
		for (int32 ChildIdx = 0; ChildIdx < ChildSubgraphs.Num(); ++ChildIdx)
		{
			UPCGGraph Child = ChildSubgraphs[ChildIdx];
			if (Child == nullptr)
			{
				continue;
			}

			FString ChildPath = Child.GetPathName();
			if (CurrentTrail.Contains(ChildPath))
			{
				bCycleFound = true;
				FJsonObject CycleEntry;
				CycleEntry.SetStringField("rootGraph", RootGraph.GetPathName());
				CycleEntry.SetStringField("cycleTarget", ChildPath);
				CycleEntry.SetNumberField("depthAtCycle", CurrentDepth + 1);
				CycleFindings.AddObject(CycleEntry);
				continue;
			}

			if (CurrentDepth < 16)
			{
				StackGraphs.Add(Child);
				StackDepths.Add(CurrentDepth + 1);
				StackTrail.Add(FString::Format("{}|{}", CurrentTrail, ChildPath));
			}
		}
	}

	if (!bCycleFound && PeakDepth > MaxSubgraphDepth)
	{
		FJsonObject DepthEntry;
		DepthEntry.SetStringField("rootGraph", RootGraph.GetPathName());
		DepthEntry.SetNumberField("peakSubgraphDepth", PeakDepth);
		DeepNestingFindings.AddObject(DepthEntry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedGraphs", AuditedGraphs);
Report.SetNumberField("cycleCount", CycleFindings.Num());
Report.SetNumberField("deepNestingCount", DeepNestingFindings.Num());
Report.SetArrayField("cycles", CycleFindings);
Report.SetArrayField("deepNesting", DeepNestingFindings);

UE_LOGFMT(LogAngelscript, Log, "Audited {} PCG graphs; detected {} subgraph cycles and {} graphs exceeding depth {}.", AuditedGraphs, CycleFindings.Num(), DeepNestingFindings.Num(), MaxSubgraphDepth);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
