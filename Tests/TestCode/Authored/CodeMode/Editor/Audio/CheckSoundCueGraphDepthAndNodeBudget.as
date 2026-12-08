/**
 * @version v1
 * @summary Audits SoundCue DAG depth and total node counts against runtime evaluation budgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AnimAudioNiagara
 * @topic Cap:ClangAutoBind
 *
 * check-sound-cue-graph-depth-and-node-budget
 */
/**
 * @begin check-sound-cue-graph-depth-and-node-budget
 * @summary Computes exact maximum graph depth using parallel worklist arrays and flags SoundCues exceeding depth 8 or 24 nodes.
 * @topic CodeMode
 */
int32 MaxAllowedDepth = 8;
int32 MaxAllowedNodes = 24;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Audio"), Assets, true);

FJsonArray OverBudgetCues;
int32 ScannedCues = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	USoundCue Cue = Cast<USoundCue>(Assets[Index].GetAsset());
	if (Cue == nullptr)
	{
		continue;
	}

	ScannedCues += 1;
	int32 MaxDepth = 0;

	if (Cue.FirstNode != nullptr)
	{
		TArray<USoundNode> NodeStack;
		TArray<int32> DepthStack;
		TMap<USoundNode, int32> BestDepth;

		NodeStack.Add(Cue.FirstNode);
		DepthStack.Add(1);
		BestDepth.Add(Cue.FirstNode, 1);

		while (NodeStack.Num() > 0)
		{
			int32 LastIdx = NodeStack.Num() - 1;
			USoundNode Current = NodeStack[LastIdx];
			int32 Depth = DepthStack[LastIdx];
			NodeStack.RemoveAt(LastIdx);
			DepthStack.RemoveAt(LastIdx);

			if (Depth > MaxDepth)
			{
				MaxDepth = Depth;
			}

			if (Depth >= 32)
			{
				continue;
			}

			for (int32 ChildIdx = 0; ChildIdx < Current.ChildNodes.Num(); ++ChildIdx)
			{
				USoundNode Child = Current.ChildNodes[ChildIdx];
				if (Child == nullptr)
				{
					continue;
				}

				int32 NextDepth = Depth + 1;
				int32 PrevDepth = 0;
				if (!BestDepth.Find(Child, PrevDepth) || NextDepth > PrevDepth)
				{
					BestDepth.Add(Child, NextDepth);
					NodeStack.Add(Child);
					DepthStack.Add(NextDepth);
				}
			}
		}
	}

	if (MaxDepth > MaxAllowedDepth || Cue.AllNodes.Num() > MaxAllowedNodes)
	{
		FJsonObject Entry;
		Entry.SetStringField("soundCue", Cue.GetPathName());
		Entry.SetNumberField("maxDepth", MaxDepth);
		Entry.SetNumberField("nodeCount", Cue.AllNodes.Num());
		OverBudgetCues.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedSoundCues", ScannedCues);
Report.SetNumberField("maxAllowedDepth", MaxAllowedDepth);
Report.SetNumberField("maxAllowedNodes", MaxAllowedNodes);
Report.SetNumberField("overBudgetCount", OverBudgetCues.Num());
Report.SetArrayField("overBudgetCues", OverBudgetCues);

UE_LOGFMT(LogAngelscript, Log, "Audited {} SoundCues for graph depth and node count; {} exceeded budget.", ScannedCues, OverBudgetCues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
