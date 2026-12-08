/**
 * @version v1
 * @summary Detects unreachable orphan USoundNode instances disconnected from the SoundCue output root.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AnimAudioNiagara
 * @topic Cap:ClangAutoBind
 *
 * detect-unreachable-orphan-sound-cue-nodes
 */
/**
 * @begin detect-unreachable-orphan-sound-cue-nodes
 * @summary Traverses SoundCue ChildNodes from FirstNode and compares reachable nodes against AllNodes to find dead graph clutter.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Audio"), Assets, true);

FJsonArray CuesWithOrphans;
int32 ScannedCues = 0;
int32 TotalOrphanNodes = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	USoundCue Cue = Cast<USoundCue>(Assets[Index].GetAsset());
	if (Cue == nullptr)
	{
		continue;
	}

	ScannedCues += 1;
	TSet<USoundNode> Visited;
	TArray<USoundNode> Worklist;

	if (Cue.FirstNode != nullptr)
	{
		Worklist.Add(Cue.FirstNode);
		Visited.Add(Cue.FirstNode);
	}

	while (Worklist.Num() > 0)
	{
		USoundNode Current = Worklist[Worklist.Num() - 1];
		Worklist.RemoveAt(Worklist.Num() - 1);

		for (int32 ChildIdx = 0; ChildIdx < Current.ChildNodes.Num(); ++ChildIdx)
		{
			USoundNode Child = Current.ChildNodes[ChildIdx];
			if (Child != nullptr && !Visited.Contains(Child))
			{
				Visited.Add(Child);
				Worklist.Add(Child);
			}
		}
	}

	FJsonArray OrphanNames;
	for (int32 NodeIdx = 0; NodeIdx < Cue.AllNodes.Num(); ++NodeIdx)
	{
		USoundNode Node = Cue.AllNodes[NodeIdx];
		if (Node != nullptr && !Visited.Contains(Node))
		{
			OrphanNames.AddString(FString::Format("{}:{}", Node.GetClass().GetName(), Node.GetName()));
			TotalOrphanNodes += 1;
		}
	}

	if (OrphanNames.Num() > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("soundCue", Cue.GetPathName());
		Entry.SetNumberField("reachableNodes", Visited.Num());
		Entry.SetNumberField("orphanCount", OrphanNames.Num());
		Entry.SetArrayField("orphans", OrphanNames);
		CuesWithOrphans.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedSoundCues", ScannedCues);
Report.SetNumberField("cuesWithOrphans", CuesWithOrphans.Num());
Report.SetNumberField("totalOrphanNodes", TotalOrphanNodes);
Report.SetArrayField("results", CuesWithOrphans);

UE_LOGFMT(LogAngelscript, Log, "Found {} unreachable USoundNode instances across {} of {} SoundCues.", TotalOrphanNodes, CuesWithOrphans.Num(), ScannedCues);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
