/**
 * @version v1
 * @summary Detects gameplay ability cancel-tag and block-tag configurations that cause self-cancellation or activation deadlocks.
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
 * check-ability-cancel-and-block-tag-deadlocks
 */
/**
 * @begin check-ability-cancel-and-block-tag-deadlocks
 * @summary Cross-checks granted FGameplayAbilitySpec AssetTags, ActivationOwnedTags, CancelAbilitiesWithTag, and BlockAbilitiesWithTag on all live ASCs.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for GAS cancel and block tag deadlock audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 AuditedSpecs = 0;
int32 SelfCancelCount = 0;
int32 PermanentBlockCount = 0;
FJsonArray Findings;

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

	FGameplayTagContainer OwnedTags;
	GASDebug::GetOwnedGameplayTags(ASC, OwnedTags);

	TArray<FGASAbilityTagSpecSnapshot> Specs;
	GASDebug::GetActivatableAbilityTagSpecs(ASC, Specs);

	for (int32 s = 0; s < Specs.Num(); ++s)
	{
		FGASAbilityTagSpecSnapshot Spec = Specs[s];
		AuditedSpecs += 1;

		bool bSelfCancels = Spec.AssetTags.HasAny(Spec.CancelAbilitiesWithTag);
		bool bSelfBlocksWhileActive = Spec.AssetTags.HasAny(Spec.BlockAbilitiesWithTag) && Spec.bRetriggerInstancedAbility;
		bool bBlockedByOwnActivationTags = Spec.ActivationBlockedTags.HasAny(Spec.ActivationOwnedTags);
		bool bActiveWhileBlocked = Spec.bIsActive && OwnedTags.HasAny(Spec.ActivationBlockedTags);

		if (bSelfCancels)
		{
			SelfCancelCount += 1;
		}
		if (bBlockedByOwnActivationTags || bSelfBlocksWhileActive)
		{
			PermanentBlockCount += 1;
		}

		if (bSelfCancels || bSelfBlocksWhileActive || bBlockedByOwnActivationTags || bActiveWhileBlocked)
		{
			FJsonObject Entry;
			Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
			Entry.SetStringField("abilityClass", Spec.AbilityClassName);
			Entry.SetBoolField("isActive", Spec.bIsActive);
			Entry.SetBoolField("selfCancels", bSelfCancels);
			Entry.SetBoolField("selfBlocksRetrigger", bSelfBlocksWhileActive);
			Entry.SetBoolField("blockedByOwnActivationTags", bBlockedByOwnActivationTags);
			Entry.SetBoolField("activeWhileBlockedByOwnedTag", bActiveWhileBlocked);
			Findings.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("auditedAbilitySpecs", AuditedSpecs);
Report.SetNumberField("selfCancelCount", SelfCancelCount);
Report.SetNumberField("permanentBlockCount", PermanentBlockCount);
Report.SetNumberField("findingCount", Findings.Num());
Report.SetArrayField("findings", Findings);

if (Findings.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "GAS cancel/block tag deadlock audit detected {} conflicts across {} ability specs.", Findings.Num(), AuditedSpecs);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "GAS cancel/block tag audit clean across {} granted ability specs.", AuditedSpecs);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
