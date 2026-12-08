/**
 * @version v1
 * @summary Audit active status effect stack caps and remaining duration timers across live combatants to detect runaway stacks or unpurged expired effects.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * validate-status-effect-stack-policy
 */
/**
 * @begin validate-status-effect-stack-policy
 * @summary Inspects stacked GameplayEffects via GASDebug on every live character to flag stack counts exceeding declared limits or negative remaining durations.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for status effect stack audit.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

FJsonArray Violations;
int32 TotalEffectsInspected = 0;

for (int32 Idx = 0; Idx < Characters.Num(); ++Idx)
{
	ACharacter Target = Characters[Idx];
	if (Target == nullptr)
	{
		continue;
	}

	TArray<FName> EffectNames;
	TArray<int32> StackCounts;
	TArray<int32> StackLimits;
	TArray<double> RemainingTimes;
	GASDebug::GetActiveEffectStackSummary(Target, EffectNames, StackCounts, StackLimits, RemainingTimes);

	for (int32 EIdx = 0; EIdx < EffectNames.Num(); ++EIdx)
	{
		TotalEffectsInspected += 1;
		int32 Count = StackCounts[EIdx];
		int32 Limit = StackLimits[EIdx];
		double Remaining = RemainingTimes[EIdx];

		bool bOverCap = (Limit > 0 && Count > Limit);
		bool bInvalidStack = (Count <= 0);
		bool bExpiredNotPurged = (Remaining < -0.5 && Remaining > -9999.0);

		if (bOverCap || bInvalidStack || bExpiredNotPurged)
		{
			FJsonObject Item;
			Item.SetStringField("character", Target.GetActorNameOrLabel());
			Item.SetStringField("effect", EffectNames[EIdx].ToString());
			Item.SetNumberField("stackCount", Count);
			Item.SetNumberField("stackLimit", Limit);
			Item.SetNumberField("remainingSeconds", Remaining);
			Item.SetBoolField("overStackCap", bOverCap);
			Item.SetBoolField("expiredNotPurged", bExpiredNotPurged);
			Violations.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("effectsInspected", TotalEffectsInspected);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetBoolField("passed", Violations.Num() == 0);
Report.SetArrayField("violations", Violations);

UE_LOGFMT(LogAngelscript, Log, "Status effect stack audit checked {} active effects ({} stack/duration violations).", TotalEffectsInspected, Violations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
