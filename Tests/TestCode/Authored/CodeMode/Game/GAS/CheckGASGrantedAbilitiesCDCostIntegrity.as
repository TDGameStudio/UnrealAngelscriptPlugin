/**
 * @version v1
 * @summary Audits granted UGameplayAbility specs across active UAbilitySystemComponents for missing cooldown/cost effects and stuck active states.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 * @topic Cap:GAS
 *
 * check-gas-granted-abilities-cd-cost-integrity
 */
/**
 * @begin check-gas-granted-abilities-cd-cost-integrity
 * @summary Uses GASDebug::DumpAbilities across live ASCs to flag abilities with zero-duration cooldowns, missing cooldown tags, or stuck active durations.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for GAS granted abilities audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray CooldownIssues;
FJsonArray StuckActiveAbilities;
int32 InspectedASCs = 0;
int32 TotalGrantedAbilities = 0;
float32 MaxExpectedActiveSeconds = 120.0f;

for (int32 i = 0; i < AllActors.Num(); ++i)
{
	AActor Actor = AllActors[i];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UAbilitySystemComponent> Comps;
	Actor.GetComponentsByClass(Comps);
	for (int32 c = 0; c < Comps.Num(); ++c)
	{
		UAbilitySystemComponent ASC = Comps[c];
		if (ASC == nullptr)
		{
			continue;
		}

		InspectedASCs++;
		TArray<FString> AbilityClasses;
		TArray<bool> IsActiveFlags;
		TArray<float32> ActiveDurations;
		TArray<bool> HasCooldownGE;
		TArray<float32> CooldownDurations;
		TArray<bool> HasCooldownTags;
		GASDebug::DumpAbilities(ASC, AbilityClasses, IsActiveFlags, ActiveDurations, HasCooldownGE, CooldownDurations, HasCooldownTags);

		for (int32 a = 0; a < AbilityClasses.Num(); ++a)
		{
			TotalGrantedAbilities++;
			FString AbilityClass = AbilityClasses[a];

			if (HasCooldownGE[a] && (!HasCooldownTags[a] || CooldownDurations[a] <= 0.0f))
			{
				FJsonObject CdIssue;
				CdIssue.SetStringField("actor", Actor.GetActorNameOrLabel());
				CdIssue.SetStringField("abilityClass", AbilityClass);
				CdIssue.SetNumberField("cooldownDuration", CooldownDurations[a]);
				CdIssue.SetBoolField("hasCooldownTags", HasCooldownTags[a]);
				CooldownIssues.AddObject(CdIssue);
			}

			if (IsActiveFlags[a] && ActiveDurations[a] > MaxExpectedActiveSeconds && !AbilityClass.Contains("Passive"))
			{
				FJsonObject Stuck;
				Stuck.SetStringField("actor", Actor.GetActorNameOrLabel());
				Stuck.SetStringField("abilityClass", AbilityClass);
				Stuck.SetNumberField("activeDurationSeconds", ActiveDurations[a]);
				StuckActiveAbilities.AddObject(Stuck);
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("inspectedASCs", InspectedASCs);
Report.SetNumberField("totalGrantedAbilities", TotalGrantedAbilities);
Report.SetNumberField("cooldownIssueCount", CooldownIssues.Num());
Report.SetNumberField("stuckActiveAbilityCount", StuckActiveAbilities.Num());
Report.SetArrayField("cooldownIssues", CooldownIssues);
Report.SetArrayField("stuckActiveAbilities", StuckActiveAbilities);

UE_LOGFMT(LogAngelscript, Log, "GAS granted abilities audit in {}: {} abilities across {} ASCs; {} cooldown issues, {} stuck active.", World.GetName(), TotalGrantedAbilities, InspectedASCs, CooldownIssues.Num(), StuckActiveAbilities.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
