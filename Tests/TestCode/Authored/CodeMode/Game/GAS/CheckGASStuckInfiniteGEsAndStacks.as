/**
 * @version v1
 * @summary Audits active GameplayEffects across all UAbilitySystemComponents to detect stuck infinite effects, runaway stacks, and expired lingering effects.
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
 * check-gas-stuck-infinite-g-es-and-stacks
 */
/**
 * @begin check-gas-stuck-infinite-g-es-and-stacks
 * @summary Uses GASDebug::DumpActiveEffects on every ASC in the current world to flag infinite GE accumulation, stack overflow, and negative remaining durations.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for active GameplayEffect audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray StuckInfiniteEffects;
FJsonArray RunawayStacks;
FJsonArray ExpiredLingeringEffects;
int32 InspectedASCs = 0;
int32 TotalActiveEffects = 0;
float32 StaleInfiniteAgeSeconds = 300.0f;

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
		TArray<FString> EffectClasses;
		TArray<float32> Durations;
		TArray<float32> TimeRemaining;
		TArray<float32> AgeSeconds;
		TArray<int32> StackCounts;
		TArray<int32> StackLimits;
		GASDebug::DumpActiveEffects(ASC, EffectClasses, Durations, TimeRemaining, AgeSeconds, StackCounts, StackLimits);

		for (int32 e = 0; e < EffectClasses.Num(); ++e)
		{
			TotalActiveEffects++;
			FString EffectClass = EffectClasses[e];
			float32 Duration = Durations[e];
			float32 Remaining = TimeRemaining[e];
			float32 Age = AgeSeconds[e];
			int32 Stacks = StackCounts[e];
			int32 Limit = StackLimits[e];

			if (Duration < 0.0f && Age > StaleInfiniteAgeSeconds && !EffectClass.Contains("Passive"))
			{
				FJsonObject Stuck;
				Stuck.SetStringField("actor", Actor.GetActorNameOrLabel());
				Stuck.SetStringField("effectClass", EffectClass);
				Stuck.SetNumberField("ageSeconds", Age);
				Stuck.SetNumberField("stacks", Stacks);
				StuckInfiniteEffects.AddObject(Stuck);
			}

			if (Limit > 0 && Stacks > Limit)
			{
				FJsonObject Overflow;
				Overflow.SetStringField("actor", Actor.GetActorNameOrLabel());
				Overflow.SetStringField("effectClass", EffectClass);
				Overflow.SetNumberField("stacks", Stacks);
				Overflow.SetNumberField("stackLimit", Limit);
				RunawayStacks.AddObject(Overflow);
			}

			if (Duration > 0.0f && Remaining < -0.5f)
			{
				FJsonObject Expired;
				Expired.SetStringField("actor", Actor.GetActorNameOrLabel());
				Expired.SetStringField("effectClass", EffectClass);
				Expired.SetNumberField("duration", Duration);
				Expired.SetNumberField("timeRemaining", Remaining);
				ExpiredLingeringEffects.AddObject(Expired);
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("inspectedASCs", InspectedASCs);
Report.SetNumberField("totalActiveEffects", TotalActiveEffects);
Report.SetNumberField("stuckInfiniteCount", StuckInfiniteEffects.Num());
Report.SetNumberField("runawayStackCount", RunawayStacks.Num());
Report.SetNumberField("expiredLingeringCount", ExpiredLingeringEffects.Num());
Report.SetArrayField("stuckInfiniteEffects", StuckInfiniteEffects);
Report.SetArrayField("runawayStacks", RunawayStacks);
Report.SetArrayField("expiredLingeringEffects", ExpiredLingeringEffects);

UE_LOGFMT(LogAngelscript, Log, "GAS active effects audit in {}: {} effects across {} ASCs; {} stale infinite, {} stack overflows, {} expired lingering.", World.GetName(), TotalActiveEffects, InspectedASCs, StuckInfiniteEffects.Num(), RunawayStacks.Num(), ExpiredLingeringEffects.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
