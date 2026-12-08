/**
 * @version v1
 * @summary Verifies that gameplay ability cooldown tags stay synchronized with active cooldown GameplayEffect handles.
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
 * check-gameplay-ability-cooldown-tag-mismatch
 */
/**
 * @begin check-gameplay-ability-cooldown-tag-mismatch
 * @summary Cross-checks every granted ability's CooldownTags against active cooldown GameplayEffect remaining durations to catch stuck or bypassed cooldowns.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for GAS cooldown tag synchronization audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 AuditedSpecs = 0;
FJsonArray Mismatches;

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

	TArray<FGASAbilityCooldownSnapshot> Cooldowns;
	GASDebug::GetAbilityCooldownSnapshots(ASC, Cooldowns);

	for (int32 c = 0; c < Cooldowns.Num(); ++c)
	{
		FGASAbilityCooldownSnapshot Cd = Cooldowns[c];
		AuditedSpecs += 1;

		bool bTagStuckWithoutEffect = (Cd.bHasCooldownTagPresent && Cd.CooldownTimeRemainingSec <= 0.0f && Cd.ActiveCooldownEffectCount == 0);
		bool bEffectMissingTag = (Cd.ActiveCooldownEffectCount > 0 && Cd.CooldownTimeRemainingSec > 0.1f && !Cd.bHasCooldownTagPresent);
		bool bNegativeRemaining = (Cd.CooldownTimeRemainingSec < -0.1f);
		bool bActiveDuringCooldown = (Cd.bAbilityCurrentlyActive && Cd.bCooldownBlocksActivation && Cd.CooldownTimeRemainingSec > 0.25f);

		if (bTagStuckWithoutEffect || bEffectMissingTag || bNegativeRemaining || bActiveDuringCooldown)
		{
			FJsonObject Entry;
			Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
			Entry.SetStringField("abilityClass", Cd.AbilityClassName);
			Entry.SetNumberField("remainingSec", Cd.CooldownTimeRemainingSec);
			Entry.SetNumberField("activeCooldownEffects", Cd.ActiveCooldownEffectCount);
			Entry.SetBoolField("hasCooldownTag", Cd.bHasCooldownTagPresent);
			Entry.SetBoolField("tagStuckWithoutEffect", bTagStuckWithoutEffect);
			Entry.SetBoolField("effectMissingTag", bEffectMissingTag);
			Entry.SetBoolField("activeDuringCooldown", bActiveDuringCooldown);
			Mismatches.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("auditedSpecs", AuditedSpecs);
Report.SetNumberField("mismatchCount", Mismatches.Num());
Report.SetArrayField("mismatches", Mismatches);

if (Mismatches.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "GAS cooldown audit detected {} cooldown tag/effect mismatches across {} ability specs.", Mismatches.Num(), AuditedSpecs);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "GAS cooldown audit passed across {} ability specs.", AuditedSpecs);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
