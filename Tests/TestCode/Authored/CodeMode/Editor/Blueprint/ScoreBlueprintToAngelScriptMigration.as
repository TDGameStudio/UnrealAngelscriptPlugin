/**
 * @version v1
 * @summary Computes a weighted Blueprint-to-AngelScript migration complexity score based on graph nodes, branches, timelines, and casts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * score-blueprint-to-angelscript-migration
 */
/**
 * @begin score-blueprint-to-angelscript-migration
 * @summary Scores each Blueprint under /Game/Gameplay by K2Node volume, Tick usage, DynamicCasts, Latent nodes, and Timelines to prioritize AngelScript migration.
 * @topic CodeMode
 */
TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Gameplay"), BlueprintAssets, true);

FJsonArray ScoredBlueprints;
int32 AuditedBlueprints = 0;
int32 HighPriorityCount = 0;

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

	int32 TotalNodes = Nodes.Num();
	int32 CastNodes = 0;
	int32 LatentNodes = 0;
	int32 TimelineNodes = 0;
	bool bHasActiveTick = false;

	for (int32 NodeIdx = 0; NodeIdx < Nodes.Num(); ++NodeIdx)
	{
		FBlueprintNodeInfo Node = Nodes[NodeIdx];
		if (Node.NodeClass == "K2Node_DynamicCast")
		{
			CastNodes += 1;
		}
		else if (Node.NodeClass == "K2Node_Timeline")
		{
			TimelineNodes += 1;
		}
		if (Node.bIsLatentAction)
		{
			LatentNodes += 1;
		}
		if (Node.NodeClass == "K2Node_Event" && Node.EventFunctionName == "ReceiveTick" && Node.bHasActiveExecOutput)
		{
			bHasActiveTick = true;
		}
	}

	int32 ComplexityScore = TotalNodes + (CastNodes * 5) + (LatentNodes * 12) + (TimelineNodes * 15) + (bHasActiveTick ? 40 : 0);
	FString Tier = "Low";
	if (ComplexityScore >= 200)
	{
		Tier = "High";
		HighPriorityCount += 1;
	}
	else if (ComplexityScore >= 80)
	{
		Tier = "Medium";
	}

	FJsonObject Entry;
	Entry.SetStringField("package", PackagePath);
	Entry.SetNumberField("complexityScore", ComplexityScore);
	Entry.SetStringField("migrationTier", Tier);
	Entry.SetNumberField("totalNodes", TotalNodes);
	Entry.SetNumberField("dynamicCasts", CastNodes);
	Entry.SetNumberField("latentNodes", LatentNodes);
	Entry.SetNumberField("timelines", TimelineNodes);
	Entry.SetBoolField("activeTick", bHasActiveTick);
	ScoredBlueprints.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("auditedBlueprints", AuditedBlueprints);
Report.SetNumberField("highPriorityCandidates", HighPriorityCount);
Report.SetArrayField("candidates", ScoredBlueprints);

UE_LOGFMT(LogAngelscript, Log, "Scored {} Blueprints for AngelScript migration: {} high-priority candidates.", AuditedBlueprints, HighPriorityCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
