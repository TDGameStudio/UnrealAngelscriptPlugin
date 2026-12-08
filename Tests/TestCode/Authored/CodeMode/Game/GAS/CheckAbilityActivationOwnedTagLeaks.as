/**
 * @version v1
 * @summary Detects ActivationOwnedTags left stranded in an actor's GameplayTag count container after the owning ability has ended.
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
 * check-ability-activation-owned-tag-leaks
 */
/**
 * @begin check-ability-activation-owned-tag-leaks
 * @summary Compares loose and replicated GameplayTag reference counts against active abilities and active GameplayEffects to flag leaked ActivationOwnedTags.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for GAS ActivationOwnedTags leak audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 AuditedActors = 0;
FJsonArray LeakedTags;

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

	AuditedActors += 1;
	TArray<FGASAbilityTagSpecSnapshot> Specs;
	GASDebug::GetActivatableAbilityTagSpecs(ASC, Specs);

	FGameplayTagContainer ActiveAbilityOwnedTags;
	FGameplayTagContainer InactiveAbilityOwnedTags;
	for (int32 s = 0; s < Specs.Num(); ++s)
	{
		if (Specs[s].bIsActive)
		{
			ActiveAbilityOwnedTags.AppendTags(Specs[s].ActivationOwnedTags);
		}
		else
		{
			InactiveAbilityOwnedTags.AppendTags(Specs[s].ActivationOwnedTags);
		}
	}

	FGameplayTagContainer ActiveEffectGrantedTags;
	GASDebug::GetActiveEffectGrantedTags(ASC, ActiveEffectGrantedTags);

	TArray<FName> CandidateTagNames;
	InactiveAbilityOwnedTags.GetGameplayTagNames(CandidateTagNames);
	for (int32 t = 0; t < CandidateTagNames.Num(); ++t)
	{
		FName TagName = CandidateTagNames[t];
		int32 TagCount = GASDebug::GetGameplayTagCount(ASC, TagName);
		if (TagCount <= 0)
		{
			continue;
		}

		bool bExplainedByActiveAbility = ActiveAbilityOwnedTags.HasTagByName(TagName);
		bool bExplainedByActiveEffect = ActiveEffectGrantedTags.HasTagByName(TagName);
		if (!bExplainedByActiveAbility && !bExplainedByActiveEffect)
		{
			FJsonObject Entry;
			Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
			Entry.SetStringField("leakedTag", TagName.ToString());
			Entry.SetNumberField("tagRefCount", TagCount);
			LeakedTags.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("auditedAscActors", AuditedActors);
Report.SetNumberField("leakedTagCount", LeakedTags.Num());
Report.SetArrayField("leakedTags", LeakedTags);

if (LeakedTags.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "GAS ActivationOwnedTag leak audit detected {} stranded tags across {} ASC actors.", LeakedTags.Num(), AuditedActors);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "GAS ActivationOwnedTag leak audit passed across {} ASC actors.", AuditedActors);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
