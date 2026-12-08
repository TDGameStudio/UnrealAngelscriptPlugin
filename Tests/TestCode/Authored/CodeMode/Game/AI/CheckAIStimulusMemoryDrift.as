/**
 * @version v1
 * @summary Audits UAIPerceptionComponent perceived actor stimulus memories for expired entries that failed to age out.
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
 * check-ai-stimulus-memory-drift
 */
/**
 * @begin check-ai-stimulus-memory-drift
 * @summary Inspects FActorPerceptionInfo last-sensed stimulus ages against each sense's MaxAge to catch memory retention leaks in UAIPerceptionComponent.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for AI stimulus memory expiration audit.");
}

const float32 ExpirationGraceSec = 1.5f;

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

int32 AuditedStimuli = 0;
int32 StaleMemoryCount = 0;
FJsonArray DriftFindings;

for (int32 i = 0; i < Controllers.Num(); ++i)
{
	AAIController AI = Controllers[i];
	if (AI == nullptr)
	{
		continue;
	}

	UAIPerceptionComponent Perception = AI.GetAIPerceptionComponent();
	if (Perception == nullptr)
	{
		continue;
	}

	TArray<FAIStimulusMemorySnapshot> Memories;
	PerceptionDebug::GetPerceivedStimulusMemories(Perception, Memories);

	for (int32 m = 0; m < Memories.Num(); ++m)
	{
		FAIStimulusMemorySnapshot Mem = Memories[m];
		AuditedStimuli += 1;

		bool bExpiredNotForgotten = (Mem.MaxAgeSec > 0.0f && Mem.AgeSec > (Mem.MaxAgeSec + ExpirationGraceSec) && !Mem.bIsExpiredFlagSet);
		bool bInvalidActorRetained = (!Mem.bTargetActorValid && Mem.bCurrentlyPerceived);
		bool bNegativeAge = (Mem.AgeSec < -0.05f);

		if (bExpiredNotForgotten || bInvalidActorRetained || bNegativeAge)
		{
			StaleMemoryCount += 1;
			FJsonObject Entry;
			Entry.SetStringField("controller", AI.GetActorNameOrLabel());
			Entry.SetStringField("sense", Mem.SenseName);
			Entry.SetStringField("target", Mem.TargetActorLabel);
			Entry.SetNumberField("ageSec", Mem.AgeSec);
			Entry.SetNumberField("maxAgeSec", Mem.MaxAgeSec);
			Entry.SetBoolField("expiredNotForgotten", bExpiredNotForgotten);
			Entry.SetBoolField("invalidActorRetained", bInvalidActorRetained);
			DriftFindings.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("auditedStimuli", AuditedStimuli);
Report.SetNumberField("staleMemoryCount", StaleMemoryCount);
Report.SetArrayField("driftFindings", DriftFindings);

if (StaleMemoryCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "AI stimulus memory audit detected {} expired or leaked perception entries out of {}.", StaleMemoryCount, AuditedStimuli);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "AI stimulus memory expiration audit clean across {} active stimulus records.", AuditedStimuli);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
