/**
 * @version v1
 * @summary Audits UBTDecorator_Cooldown, UBTDecorator_TimeLimit, and UBTTask_Wait nodes for zero, negative, or excessive duration parameters.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:BehaviorTreeInspect
 *
 * check-bt-cooldown-and-time-limit-zero-duration
 */
/**
 * @begin check-bt-cooldown-and-time-limit-zero-duration
 * @summary Scans timing-sensitive decorators and wait tasks across all UBehaviorTree assets to flag non-positive durations or extreme waits above 60 seconds.
 * @topic CodeMode
 */
float32 MaxReasonableWaitSec = 60.0f;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray Anomalies;
int32 ScannedTrees = 0;
int32 ZeroOrNegativeCount = 0;
int32 ExcessiveDurationCount = 0;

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

		FString ParamName = "";
		float32 Duration = 0.0f;
		if (!BehaviorTreeAudit::TryGetNodeDurationSeconds(Node, ParamName, Duration))
		{
			continue;
		}

		bool bInvalidZero = Duration <= 0.0f;
		bool bExcessive = Duration > MaxReasonableWaitSec;

		if (bInvalidZero || bExcessive)
		{
			if (bInvalidZero)
			{
				ZeroOrNegativeCount += 1;
			}
			else
			{
				ExcessiveDurationCount += 1;
			}

			FJsonObject Item;
			Item.SetStringField("behaviorTree", Tree.GetPathName());
			Item.SetStringField("nodeName", Node.GetNodeName());
			Item.SetStringField("nodeClass", Node.GetClass().GetName());
			Item.SetStringField("parameter", ParamName);
			Item.SetNumberField("durationSeconds", Duration);
			Item.SetStringField("issue", bInvalidZero ? "ZeroOrNegativeDuration" : "ExcessiveDuration");
			Anomalies.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedBehaviorTrees", ScannedTrees);
Report.SetNumberField("zeroOrNegativeCount", ZeroOrNegativeCount);
Report.SetNumberField("excessiveDurationCount", ExcessiveDurationCount);
Report.SetArrayField("anomalies", Anomalies);

if (Anomalies.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} BT timing anomalies ({} zero/negative, {} > {}s) across {} trees.", Anomalies.Num(), ZeroOrNegativeCount, ExcessiveDurationCount, MaxReasonableWaitSec, ScannedTrees);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All cooldown, time-limit, and wait durations across {} BehaviorTrees are within valid bounds.", ScannedTrees);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
