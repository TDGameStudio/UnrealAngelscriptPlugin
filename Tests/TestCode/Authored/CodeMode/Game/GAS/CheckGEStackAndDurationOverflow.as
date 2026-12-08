/**
 * @version v1
 * @summary Audits active GameplayEffect handles across world ASCs for stack overflow, expired remaining durations, or inhibited infinite effects.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GAS
 * @topic Cap:RuntimeDeepDebug
 *
 * check-ge-stack-and-duration-overflow
 */
/**
 * @begin check-ge-stack-and-duration-overflow
 * @summary Inspects FActiveGameplayEffectsContainer entries on every ASC actor to detect expired non-removed effects and stack counts exceeding configured StackLimitCount.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for GameplayEffect stack and duration audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 AuditedEffects = 0;
int32 StackOverflowCount = 0;
int32 ExpiredLingeringCount = 0;
FJsonArray Anomalies;

for (int32 i = 0; i < Actors.Num(); ++i)
{
	AActor Actor = Actors[i];
	if (Actor == nullptr)
	{
		continue;
	}

	UAbilitySystemComponent ASC = GASDebug::GetAbilitySystemComponent(Actor);
	if (ASC == nullptr)
	{
		continue;
	}

	TArray<FGASActiveEffectSnapshot> Effects;
	GASDebug::GetActiveGameplayEffects(ASC, Effects);

	for (int32 e = 0; e < Effects.Num(); ++e)
	{
		FGASActiveEffectSnapshot Eff = Effects[e];
		AuditedEffects += 1;

		bool bStackOverflow = (Eff.StackLimitCount > 0 && Eff.StackCount > Eff.StackLimitCount);
		bool bZeroStacks = (Eff.StackCount <= 0);
		bool bExpiredStillPresent = (Eff.bHasDuration && Eff.TimeRemainingSec < -0.25f);
		bool bNegativePeriod = (Eff.PeriodSec < 0.0f);

		if (bStackOverflow)
		{
			StackOverflowCount += 1;
		}
		if (bExpiredStillPresent)
		{
			ExpiredLingeringCount += 1;
		}

		if (bStackOverflow || bZeroStacks || bExpiredStillPresent || bNegativePeriod)
		{
			FJsonObject Entry;
			Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
			Entry.SetStringField("effectClass", Eff.EffectClassName);
			Entry.SetNumberField("stackCount", Eff.StackCount);
			Entry.SetNumberField("stackLimit", Eff.StackLimitCount);
			Entry.SetNumberField("timeRemainingSec", Eff.TimeRemainingSec);
			Entry.SetBoolField("isInhibited", Eff.bIsInhibited);
			Entry.SetBoolField("stackOverflow", bStackOverflow);
			Entry.SetBoolField("expiredStillPresent", bExpiredStillPresent);
			Anomalies.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("auditedActiveEffects", AuditedEffects);
Report.SetNumberField("stackOverflowCount", StackOverflowCount);
Report.SetNumberField("expiredLingeringCount", ExpiredLingeringCount);
Report.SetNumberField("anomalyCount", Anomalies.Num());
Report.SetArrayField("anomalies", Anomalies);

if (Anomalies.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "GameplayEffect audit flagged {} anomalous effects ({} stack overflows, {} expired lingering).", Anomalies.Num(), StackOverflowCount, ExpiredLingeringCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "GameplayEffect stack and duration audit passed across {} active effects.", AuditedEffects);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
