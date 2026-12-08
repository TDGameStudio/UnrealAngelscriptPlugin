/**
 * @version v1
 * @summary Audits AIPerceptionComponent perceived stimuli for expired age, low strength, and stale unforgotten targets via Clang C++ internals.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-ai-perception-stimulus-age
 */
/**
 * @begin inspect-ai-perception-stimulus-age
 * @summary Queries PerceptionDebug::GetPerceivedStimuli across all UAIPerceptionComponents to surface stale or expired sensory memories.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for AI perception stimulus age audit.");
}

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

float32 StaleAgeThresholdSec = 30.0f;
FJsonArray StaleStimuli;
int32 TotalStimuli = 0;

for (int32 Index = 0; Index < Controllers.Num(); ++Index)
{
	AAIController AI = Controllers[Index];
	if (AI == nullptr)
	{
		continue;
	}

	UAIPerceptionComponent Perception = AI.GetAIPerceptionComponent();
	if (Perception == nullptr)
	{
		continue;
	}

	TArray<FAIPerceivedStimulusInfo> Stimuli = PerceptionDebug::GetPerceivedStimuli(Perception);
	for (int32 StimIdx = 0; StimIdx < Stimuli.Num(); ++StimIdx)
	{
		FAIPerceivedStimulusInfo Stim = Stimuli[StimIdx];
		TotalStimuli += 1;

		bool bStale = (Stim.AgeSeconds > StaleAgeThresholdSec && !Stim.bSuccessfullySensed);
		bool bZeroStrength = (Stim.Strength <= 0.0f);
		if (bStale || bZeroStrength || Stim.bIsExpired)
		{
			FJsonObject Entry;
			Entry.SetStringField("controller", AI.GetActorNameOrLabel());
			Entry.SetStringField("targetActor", Stim.TargetActorName);
			Entry.SetStringField("senseName", Stim.SenseName);
			Entry.SetNumberField("ageSeconds", Stim.AgeSeconds);
			Entry.SetNumberField("strength", Stim.Strength);
			Entry.SetBoolField("isExpired", Stim.bIsExpired);
			StaleStimuli.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalStimuliInspected", TotalStimuli);
Report.SetNumberField("staleOrExpiredCount", StaleStimuli.Num());
Report.SetArrayField("staleStimuli", StaleStimuli);

UE_LOGFMT(LogAngelscript, Log, "AI Perception stimulus audit: {} stale/expired/zero-strength stimuli out of {}.", StaleStimuli.Num(), TotalStimuli);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
