/**
 * @version v1
 * @summary Audits UBTService tick intervals and random deviations across UBehaviorTree assets to catch sub-100ms CPU spikes and unjittered ticks.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:BehaviorTreeInspect
 *
 * check-bt-service-tick-interval-budgets
 */
/**
 * @begin check-bt-service-tick-interval-budgets
 * @summary Inspects UBTService::Interval and RandomDeviation on every service node under /Game and flags intervals below 0.10s or zero deviation on frequent services.
 * @topic CodeMode
 */
float32 MinBudgetIntervalSec = 0.10f;
float32 JitterRequiredThresholdSec = 0.25f;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray Violations;
int32 ScannedTrees = 0;
int32 TotalServices = 0;
int32 TooFastCount = 0;
int32 UnjitteredCount = 0;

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
	TArray<UBTService> Services;
	BehaviorTreeAudit::CollectAllServices(Tree, Services);

	for (int32 SIdx = 0; SIdx < Services.Num(); ++SIdx)
	{
		UBTService Service = Services[SIdx];
		if (Service == nullptr)
		{
			continue;
		}

		TotalServices += 1;
		float32 Interval = BehaviorTreeAudit::GetServiceInterval(Service);
		float32 Deviation = BehaviorTreeAudit::GetServiceRandomDeviation(Service);

		bool bTooFast = Interval < MinBudgetIntervalSec;
		bool bNoJitter = (Interval <= JitterRequiredThresholdSec) && (Deviation <= 0.001f);

		if (bTooFast || bNoJitter)
		{
			if (bTooFast)
			{
				TooFastCount += 1;
			}
			if (bNoJitter)
			{
				UnjitteredCount += 1;
			}

			FJsonObject Entry;
			Entry.SetStringField("behaviorTree", Tree.GetPathName());
			Entry.SetStringField("serviceName", Service.GetNodeName());
			Entry.SetStringField("serviceClass", Service.GetClass().GetName());
			Entry.SetNumberField("intervalSeconds", Interval);
			Entry.SetNumberField("randomDeviationSeconds", Deviation);
			Entry.SetBoolField("belowMinBudget", bTooFast);
			Entry.SetBoolField("missingJitter", bNoJitter);
			Violations.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedBehaviorTrees", ScannedTrees);
Report.SetNumberField("totalServicesInspected", TotalServices);
Report.SetNumberField("minBudgetIntervalSec", MinBudgetIntervalSec);
Report.SetNumberField("tooFastServiceCount", TooFastCount);
Report.SetNumberField("unjitteredServiceCount", UnjitteredCount);
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Flagged {} of {} BT services ({} below {}s, {} missing jitter).", Violations.Num(), TotalServices, TooFastCount, MinBudgetIntervalSec, UnjitteredCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} BT services across {} BehaviorTrees meet tick-interval and jitter budgets.", TotalServices, ScannedTrees);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
