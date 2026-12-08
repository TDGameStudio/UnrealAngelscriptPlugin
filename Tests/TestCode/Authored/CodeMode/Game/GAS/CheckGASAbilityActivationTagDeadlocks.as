/**
 * @version v1
 * @summary Detects GAS ability activation tag deadlocks where ActivationRequiredTags and ActivationBlockedTags conflict or self-block.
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
 * check-gas-ability-activation-tag-deadlocks
 */
/**
 * @begin check-gas-ability-activation-tag-deadlocks
 * @summary Inspects granted UGameplayAbility tag containers on live ASCs to catch overlapping required/blocked tags and self-canceling tag rules.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for GAS ability tag deadlock audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray DeadlockedAbilities;
int32 CheckedAbilities = 0;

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

		TArray<FString> AbilityClasses;
		TArray<FGameplayTagContainer> RequiredTagsList;
		TArray<FGameplayTagContainer> BlockedTagsList;
		TArray<FGameplayTagContainer> OwnedTagsList;
		TArray<FGameplayTagContainer> CancelTagsList;
		GASDebug::DumpAbilityTagRules(ASC, AbilityClasses, RequiredTagsList, BlockedTagsList, OwnedTagsList, CancelTagsList);

		for (int32 a = 0; a < AbilityClasses.Num(); ++a)
		{
			CheckedAbilities++;
			FGameplayTagContainer Req = RequiredTagsList[a];
			FGameplayTagContainer Blk = BlockedTagsList[a];
			FGameplayTagContainer Owned = OwnedTagsList[a];
			FGameplayTagContainer Cancel = CancelTagsList[a];

			bool bReqBlkOverlap = Req.HasAny(Blk);
			bool bSelfCancel = Owned.HasAny(Cancel);

			if (bReqBlkOverlap || bSelfCancel)
			{
				FJsonObject Deadlock;
				Deadlock.SetStringField("actor", Actor.GetActorNameOrLabel());
				Deadlock.SetStringField("abilityClass", AbilityClasses[a]);
				Deadlock.SetBoolField("requiredOverlapsBlocked", bReqBlkOverlap);
				Deadlock.SetBoolField("activationOwnedOverlapsCancel", bSelfCancel);
				Deadlock.SetStringField("requiredTags", Req.ToStringSimple());
				Deadlock.SetStringField("blockedTags", Blk.ToStringSimple());
				DeadlockedAbilities.AddObject(Deadlock);
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("checkedAbilities", CheckedAbilities);
Report.SetNumberField("deadlockCount", DeadlockedAbilities.Num());
Report.SetArrayField("deadlockedAbilities", DeadlockedAbilities);

if (DeadlockedAbilities.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "GAS ability tag deadlock audit found {} conflicting abilities out of {} inspected.", DeadlockedAbilities.Num(), CheckedAbilities);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "GAS ability tag deadlock audit passed across {} granted abilities in {}.", CheckedAbilities, World.GetName());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
