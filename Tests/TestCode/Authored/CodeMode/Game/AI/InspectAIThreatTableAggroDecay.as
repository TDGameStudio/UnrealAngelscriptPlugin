/**
 * @version v1
 * @summary Audits AI threat tables and aggro decay timers for dead targets, NaN threat values, or stalled decay states.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AI
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-ai-threat-table-aggro-decay
 */
/**
 * @begin inspect-ai-threat-table-aggro-decay
 * @summary Inspects every AAIController threat list to detect non-finite scores, negative threat, stale dead-actor entries, and frozen aggro decay timers.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for AI threat table and aggro decay audit.");
}

const float32 MaxUnseenBeforeDecaySec = 15.0f;

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

int32 AuditedEntries = 0;
int32 StaleDeadTargets = 0;
int32 StalledDecayCount = 0;
FJsonArray Findings;

for (int32 i = 0; i < Controllers.Num(); ++i)
{
	AAIController AI = Controllers[i];
	if (AI == nullptr)
	{
		continue;
	}

	TArray<FAIThreatEntrySnapshot> ThreatList;
	AISquadDebug::GetThreatTableEntries(AI, ThreatList);

	for (int32 t = 0; t < ThreatList.Num(); ++t)
	{
		FAIThreatEntrySnapshot Row = ThreatList[t];
		AuditedEntries += 1;

		bool bInvalidScore = (!FMath::IsFinite(Row.ThreatScore) || Row.ThreatScore < 0.0f);
		bool bDeadTargetLingering = (!Row.bTargetAlive && Row.ThreatScore > 0.0f);
		bool bDecayStalled = (Row.TimeSinceLastStimulusSec > MaxUnseenBeforeDecaySec && Row.DecayRatePerSec <= 0.001f && Row.ThreatScore > 0.0f);
		bool bZeroThreatNotPruned = (Row.ThreatScore == 0.0f && Row.TimeSinceLastStimulusSec > 5.0f);

		if (bDeadTargetLingering)
		{
			StaleDeadTargets += 1;
		}
		if (bDecayStalled)
		{
			StalledDecayCount += 1;
		}

		if (bInvalidScore || bDeadTargetLingering || bDecayStalled || bZeroThreatNotPruned)
		{
			FJsonObject Entry;
			Entry.SetStringField("controller", AI.GetActorNameOrLabel());
			Entry.SetStringField("target", Row.TargetActorLabel);
			Entry.SetNumberField("threatScore", Row.ThreatScore);
			Entry.SetNumberField("decayRatePerSec", Row.DecayRatePerSec);
			Entry.SetNumberField("unseenSec", Row.TimeSinceLastStimulusSec);
			Entry.SetBoolField("invalidScore", bInvalidScore);
			Entry.SetBoolField("deadTargetLingering", bDeadTargetLingering);
			Entry.SetBoolField("decayStalled", bDecayStalled);
			Findings.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("controllersAudited", Controllers.Num());
Report.SetNumberField("threatEntriesAudited", AuditedEntries);
Report.SetNumberField("staleDeadTargets", StaleDeadTargets);
Report.SetNumberField("stalledDecayCount", StalledDecayCount);
Report.SetArrayField("findings", Findings);

if (Findings.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "AI threat table audit detected {} anomalies ({} dead targets, {} stalled decay timers).", Findings.Num(), StaleDeadTargets, StalledDecayCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "AI threat table audit clean across {} entries on {} AI controllers.", AuditedEntries, Controllers.Num());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
