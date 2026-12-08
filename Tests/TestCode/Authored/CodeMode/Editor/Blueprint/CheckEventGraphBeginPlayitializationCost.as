/**
 * @version v1
 * @summary Audits ReceiveBeginPlay execution chains for synchronous blocking asset loads and heavy spawn bursts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorHybrid
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-event-graph-begin-playitialization-cost
 */
/**
 * @begin check-event-graph-begin-playitialization-cost
 * @summary Traces ReceiveBeginPlay chains in Actor Blueprints to detect LoadAssetBlocking, LoadClassAssetBlocking, and high SpawnActor counts that cause streaming hitches.
 * @topic CodeMode
 */
TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), BlueprintAssets, true);

FJsonArray HitchRisks;
int32 AuditedBlueprints = 0;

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

	int32 BlockingLoads = 0;
	int32 SpawnCalls = 0;
	int32 WidgetCreates = 0;

	for (int32 NodeIdx = 0; NodeIdx < Nodes.Num(); ++NodeIdx)
	{
		FBlueprintNodeInfo Node = Nodes[NodeIdx];
		if (!BlueprintAudit::IsReachableFromEvent(PackagePath, Node.NodeGuid, "ReceiveBeginPlay"))
		{
			continue;
		}

		if (Node.TargetMemberName == "LoadAssetBlocking" || Node.TargetMemberName == "LoadClassAssetBlocking")
		{
			BlockingLoads += 1;
		}
		else if (Node.NodeClass == "K2Node_SpawnActorFromClass")
		{
			SpawnCalls += 1;
		}
		else if (Node.NodeClass == "K2Node_CreateWidget")
		{
			WidgetCreates += 1;
		}
	}

	if (BlockingLoads > 0 || SpawnCalls >= 3 || WidgetCreates >= 2)
	{
		FJsonObject Risk;
		Risk.SetStringField("package", PackagePath);
		Risk.SetNumberField("blockingLoadsInBeginPlay", BlockingLoads);
		Risk.SetNumberField("spawnActorCallsInBeginPlay", SpawnCalls);
		Risk.SetNumberField("createWidgetCallsInBeginPlay", WidgetCreates);
		HitchRisks.AddObject(Risk);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedBlueprints", AuditedBlueprints);
Report.SetNumberField("beginPlayHitchRisks", HitchRisks.Num());
Report.SetArrayField("risks", HitchRisks);

UE_LOGFMT(LogAngelscript, Log, "Audited BeginPlay chains across {} Blueprints; flagged {} streaming hitch risks.", AuditedBlueprints, HitchRisks.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
