/**
 * @version v1
 * @summary Probe live combatant health and damage clamping via CombatDebug to ensure overkill, negative damage, and NaN payloads are safely bounded.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * probe-damage-clamping-and-overkill-math
 */
/**
 * @begin probe-damage-clamping-and-overkill-math
 * @summary Evaluates live damage clamping invariants across active ACharacter combatants to catch health underflow, overkill NaN propagation, or max-health breaches.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for damage clamping probe.");
}

TArray<ACharacter> Combatants;
GetAllActorsOfClass(Combatants);

FJsonArray Violations;
int32 InspectedCount = 0;

for (int32 Idx = 0; Idx < Combatants.Num(); ++Idx)
{
	ACharacter Actor = Combatants[Idx];
	if (Actor == nullptr)
	{
		continue;
	}

	InspectedCount += 1;
	double CurrentHealth = CombatDebug::GetCurrentHealth(Actor);
	double MaxHealth = CombatDebug::GetMaxHealth(Actor);
	double LastRawDamage = CombatDebug::GetLastRawDamageReceived(Actor);
	double LastAppliedDamage = CombatDebug::GetLastAppliedDamage(Actor);

	bool bInvalidMax = MaxHealth <= 0.0 || !FMath::IsFinite(MaxHealth);
	bool bHealthOutOfBounds = !FMath::IsFinite(CurrentHealth) || CurrentHealth < 0.0 || CurrentHealth > MaxHealth + 0.01;
	bool bNegativeDamageApplied = !FMath::IsFinite(LastAppliedDamage) || LastAppliedDamage < 0.0;
	bool bAppliedExceedsRaw = LastRawDamage >= 0.0 && LastAppliedDamage > LastRawDamage + 0.01;

	if (bInvalidMax || bHealthOutOfBounds || bNegativeDamageApplied || bAppliedExceedsRaw)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetNumberField("currentHealth", CurrentHealth);
		Item.SetNumberField("maxHealth", MaxHealth);
		Item.SetNumberField("lastRawDamage", LastRawDamage);
		Item.SetNumberField("lastAppliedDamage", LastAppliedDamage);
		Item.SetBoolField("invalidMaxHealth", bInvalidMax);
		Item.SetBoolField("healthOutOfBounds", bHealthOutOfBounds);
		Item.SetBoolField("negativeDamageApplied", bNegativeDamageApplied);
		Item.SetBoolField("appliedExceedsRaw", bAppliedExceedsRaw);
		Violations.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("inspectedCombatants", InspectedCount);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetBoolField("passed", Violations.Num() == 0);
Report.SetArrayField("violations", Violations);

UE_LOGFMT(LogAngelscript, Log, "Damage clamping probe inspected {} combatants ({} clamping violations).", InspectedCount, Violations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
