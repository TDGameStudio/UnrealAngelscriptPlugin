/**
 * @version v1
 * @summary Detects orphaned SaveCachedPose nodes in AnimBlueprints that are never referenced by any UseCachedPose node.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 * @topic Cap:BPGraph
 *
 * detect-unused-anim-graph-cached-poses
 */
/**
 * @begin detect-unused-anim-graph-cached-poses
 * @summary Traverses UAnimBlueprint graph nodes to cross-reference UAnimGraphNode_SaveCachedPose definitions against UAnimGraphNode_UseCachedPose consumers.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), Assets, true);

int32 ScannedAnimBps = 0;
int32 TotalUnusedPoses = 0;
FJsonArray Findings;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UAnimBlueprint AnimBp = Cast<UAnimBlueprint>(Assets[Index].GetAsset());
	if (AnimBp == nullptr)
	{
		continue;
	}

	ScannedAnimBps += 1;
	TArray<UEdGraphNode> AllNodes;
	BlueprintAudit::GetAllNodes(AnimBp, AllNodes);

	TArray<FString> SavedPoseNames;
	TMap<FString, int32> UsedPoseCounts;

	for (int32 NIdx = 0; NIdx < AllNodes.Num(); ++NIdx)
	{
		UAnimGraphNode_SaveCachedPose SaveNode = Cast<UAnimGraphNode_SaveCachedPose>(AllNodes[NIdx]);
		if (SaveNode != nullptr)
		{
			SavedPoseNames.Add(SaveNode.CacheName);
			continue;
		}

		UAnimGraphNode_UseCachedPose UseNode = Cast<UAnimGraphNode_UseCachedPose>(AllNodes[NIdx]);
		if (UseNode != nullptr)
		{
			FString UsedName = UseNode.GetNameOfCache();
			int32 Prev = 0;
			if (UsedPoseCounts.Find(UsedName, Prev))
			{
				UsedPoseCounts.Add(UsedName, Prev + 1);
			}
			else
			{
				UsedPoseCounts.Add(UsedName, 1);
			}
		}
	}

	FJsonArray UnusedPoses;
	for (int32 SIdx = 0; SIdx < SavedPoseNames.Num(); ++SIdx)
	{
		int32 UseCount = 0;
		if (!UsedPoseCounts.Find(SavedPoseNames[SIdx], UseCount) || UseCount == 0)
		{
			UnusedPoses.AddString(SavedPoseNames[SIdx]);
			TotalUnusedPoses += 1;
		}
	}

	if (UnusedPoses.Num() > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("animBlueprint", AnimBp.GetPathName());
		Entry.SetNumberField("savedPoseCount", SavedPoseNames.Num());
		Entry.SetNumberField("unusedPoseCount", UnusedPoses.Num());
		Entry.SetArrayField("unusedPoses", UnusedPoses);
		Findings.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedAnimBlueprints", ScannedAnimBps);
Report.SetNumberField("totalUnusedCachedPoses", TotalUnusedPoses);
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Scanned {} AnimBlueprints; found {} unused SaveCachedPose nodes.", ScannedAnimBps, TotalUnusedPoses);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
