/**
 * @version v1
 * @summary Audits BlackboardComponent observer delegate counts via Clang C++ internals to detect leaked key-change subscriptions.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * profile-blackboard-observer-count
 */
/**
 * @begin profile-blackboard-observer-count
 * @summary Inspects internal UBlackboardComponent::Observers multimap counts and flags blackboards exceeding observer thresholds.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Blackboard observer count audit.");
}

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

int32 HighObserverThreshold = 48;
FJsonArray HeavyBlackboards;
int32 TotalObservers = 0;
int32 MaxObserversSeen = 0;

for (int32 Index = 0; Index < Controllers.Num(); ++Index)
{
	AAIController AI = Controllers[Index];
	if (AI == nullptr || AI.GetBlackboardComponent() == nullptr)
	{
		continue;
	}

	UBlackboardComponent BB = AI.GetBlackboardComponent();
	FBlackboardObserverStats Stats = Blackboard::GetObserverStats(BB);
	TotalObservers += Stats.TotalObserverCount;
	if (Stats.TotalObserverCount > MaxObserversSeen)
	{
		MaxObserversSeen = Stats.TotalObserverCount;
	}

	if (Stats.TotalObserverCount > HighObserverThreshold || Stats.UnboundStaleObserverCount > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("controller", AI.GetActorNameOrLabel());
		Entry.SetNumberField("totalObservers", Stats.TotalObserverCount);
		Entry.SetNumberField("staleObservers", Stats.UnboundStaleObserverCount);
		Entry.SetNumberField("queuedNotifications", Stats.PausedNotificationCount);
		HeavyBlackboards.AddObject(Entry);
		UE_LOGFMT(LogAngelscript, Warning, "Blackboard on {} has {} observers ({} stale).", AI.GetActorNameOrLabel(), Stats.TotalObserverCount, Stats.UnboundStaleObserverCount);
	}
}

FJsonObject Report;
Report.SetNumberField("totalObserversAcrossWorld", TotalObservers);
Report.SetNumberField("maxObserversOnSingleAgent", MaxObserversSeen);
Report.SetNumberField("flaggedBlackboardCount", HeavyBlackboards.Num());
Report.SetArrayField("flaggedBlackboards", HeavyBlackboards);

UE_LOGFMT(LogAngelscript, Log, "Blackboard observer audit: {} total observers, max {}/agent, {} flagged.", TotalObservers, MaxObserversSeen, HeavyBlackboards.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
