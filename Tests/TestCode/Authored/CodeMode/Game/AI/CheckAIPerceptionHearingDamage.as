/**
 * @version v1
 * @summary Audits AI hearing and damage sense listener configurations for disabled hostile affiliation or oversized hearing ranges.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-ai-perception-hearing-damage
 */
/**
 * @begin check-ai-perception-hearing-damage
 * @summary Inspects UAISenseConfig_Hearing and UAISenseConfig_Damage settings on all UAIPerceptionComponents via PerceptionDebug.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for AI hearing and damage sense audit.");
}

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

float32 MaxReasonableHearingCm = 8000.0f;
FJsonArray FlaggedListeners;
int32 ListenersAudited = 0;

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

	ListenersAudited += 1;
	FAIHearingDamageConfigSnapshot Config = PerceptionDebug::GetHearingAndDamageConfig(Perception);
	bool bOversizedHearing = (Config.bHasHearingSense && Config.HearingRangeCm > MaxReasonableHearingCm);
	bool bIgnoresEnemies = (Config.bHasHearingSense && !Config.bHearingDetectsEnemies);
	bool bMissingDamageSense = (!Config.bHasDamageSense);

	if (bOversizedHearing || bIgnoresEnemies || bMissingDamageSense)
	{
		FJsonObject Entry;
		Entry.SetStringField("controller", AI.GetActorNameOrLabel());
		Entry.SetBoolField("hasHearing", Config.bHasHearingSense);
		Entry.SetNumberField("hearingRangeCm", Config.HearingRangeCm);
		Entry.SetBoolField("oversizedHearing", bOversizedHearing);
		Entry.SetBoolField("hearingIgnoresEnemies", bIgnoresEnemies);
		Entry.SetBoolField("missingDamageSense", bMissingDamageSense);
		FlaggedListeners.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("listenersAudited", ListenersAudited);
Report.SetNumberField("flaggedListenerCount", FlaggedListeners.Num());
Report.SetArrayField("flaggedListeners", FlaggedListeners);

UE_LOGFMT(LogAngelscript, Log, "AI Hearing/Damage sense audit: {} flagged perception listeners out of {}.", FlaggedListeners.Num(), ListenersAudited);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
