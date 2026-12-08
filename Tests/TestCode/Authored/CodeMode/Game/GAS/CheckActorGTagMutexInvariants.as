/**
 * @version v1
 * @summary Asserts mutually exclusive GameplayTag state invariants across all world actors owning GameplayTags or AbilitySystemComponents.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GameplayTags
 * @topic Cap:RuntimeDeepDebug
 *
 * check-actor-g-tag-mutex-invariants
 */
/**
 * @begin check-actor-g-tag-mutex-invariants
 * @summary Evaluates live owned GameplayTags on world actors against mutually exclusive state pairs such as Dead/Alive, Stunned/Dashing, and Grounded/Airborne.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for GameplayTag invariant audit.");
}

TArray<FName> ExclusiveLeft;
TArray<FName> ExclusiveRight;
ExclusiveLeft.Add(FName("State.Dead"));
ExclusiveRight.Add(FName("State.Alive"));
ExclusiveLeft.Add(FName("State.Stunned"));
ExclusiveRight.Add(FName("State.Dashing"));
ExclusiveLeft.Add(FName("State.Movement.Grounded"));
ExclusiveRight.Add(FName("State.Movement.Airborne"));
ExclusiveLeft.Add(FName("State.Combat.Invulnerable"));
ExclusiveRight.Add(FName("State.Combat.Vulnerable"));

UGameplayTagsManager TagsManager = UGameplayTagsManager::Get();
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray Violations;
int32 AuditedActors = 0;

for (int32 i = 0; i < AllActors.Num(); ++i)
{
	AActor Actor = AllActors[i];
	if (Actor == nullptr)
	{
		continue;
	}

	FGameplayTagContainer OwnedTags;
	if (!GameplayTagsDebug::GetActorOwnedGameplayTags(Actor, OwnedTags))
	{
		continue;
	}

	AuditedActors++;
	for (int32 p = 0; p < ExclusiveLeft.Num(); ++p)
	{
		FGameplayTag TagA = TagsManager.RequestGameplayTag(ExclusiveLeft[p], false);
		FGameplayTag TagB = TagsManager.RequestGameplayTag(ExclusiveRight[p], false);
		if (!TagA.IsValid() || !TagB.IsValid())
		{
			continue;
		}

		if (OwnedTags.HasTag(TagA) && OwnedTags.HasTag(TagB))
		{
			FJsonObject Violation;
			Violation.SetStringField("actor", Actor.GetActorNameOrLabel());
			Violation.SetStringField("class", Actor.GetClass().GetName());
			Violation.SetStringField("tagA", TagA.ToString());
			Violation.SetStringField("tagB", TagB.ToString());
			Violations.AddObject(Violation);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("auditedTagActors", AuditedActors);
Report.SetNumberField("invariantRuleCount", ExclusiveLeft.Num());
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "GameplayTag invariant audit in {} found {} mutually-exclusive state violations across {} actors.", World.GetName(), Violations.Num(), AuditedActors);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "GameplayTag invariant audit in {} passed across {} tagged actors.", World.GetName(), AuditedActors);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
