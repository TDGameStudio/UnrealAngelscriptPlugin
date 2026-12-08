/**
 * @version v1
 * @summary Audits active BehaviorTree services for sub-100ms tick intervals or zero random deviation that cause synchronized AI frame spikes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * profile-bt-service-tick-frequencies
 */
/**
 * @begin profile-bt-service-tick-frequencies
 * @summary Inspects active UBTService intervals and random deviations via BTDebug::GetActiveServices to catch high-frequency service herds.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for BehaviorTree service frequency audit.");
}

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

float32 MinSafeIntervalSec = 0.1f;
FJsonArray AggressiveServices;
int32 TotalServicesInspected = 0;

for (int32 Index = 0; Index < Controllers.Num(); ++Index)
{
	AAIController AI = Controllers[Index];
	if (AI == nullptr)
	{
		continue;
	}

	UBehaviorTreeComponent BTComp = Cast<UBehaviorTreeComponent>(AI.GetBrainComponent());
	if (BTComp == nullptr)
	{
		continue;
	}

	TArray<FBTServiceTickInfo> Services = BTDebug::GetActiveServices(BTComp);
	for (int32 SvcIdx = 0; SvcIdx < Services.Num(); ++SvcIdx)
	{
		FBTServiceTickInfo Svc = Services[SvcIdx];
		TotalServicesInspected += 1;

		bool bTooFast = (Svc.IntervalSeconds < MinSafeIntervalSec);
		bool bNoJitter = (Svc.RandomDeviationSeconds <= 0.001f && Svc.IntervalSeconds <= 0.5f);
		if (bTooFast || bNoJitter)
		{
			FJsonObject Entry;
			Entry.SetStringField("controller", AI.GetActorNameOrLabel());
			Entry.SetStringField("serviceName", Svc.ServiceName);
			Entry.SetNumberField("intervalSeconds", Svc.IntervalSeconds);
			Entry.SetNumberField("randomDeviationSeconds", Svc.RandomDeviationSeconds);
			Entry.SetBoolField("belowSafeInterval", bTooFast);
			Entry.SetBoolField("missingJitter", bNoJitter);
			AggressiveServices.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalActiveServices", TotalServicesInspected);
Report.SetNumberField("flaggedServiceCount", AggressiveServices.Num());
Report.SetArrayField("flaggedServices", AggressiveServices);

UE_LOGFMT(LogAngelscript, Log, "BT service frequency audit: {} aggressive/unjittered services out of {}.", AggressiveServices.Num(), TotalServicesInspected);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
