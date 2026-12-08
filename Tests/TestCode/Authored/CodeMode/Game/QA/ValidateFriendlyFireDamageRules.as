/**
 * @version v1
 * @summary Verify friendly-fire and team-affinity damage rules across active characters to ensure same-team damage policies are consistently enforced.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * validate-friendly-fire-damage-rules
 */
/**
 * @begin validate-friendly-fire-damage-rules
 * @summary Evaluates pairwise team damage permissions among live combatants against the active game mode friendly-fire policy and flags rule mismatches.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for friendly-fire rule audit.");
}

bool bFriendlyFireEnabled = CombatDebug::IsFriendlyFireEnabled(World);
TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

FJsonArray Mismatches;
int32 PairsChecked = 0;

for (int32 AIdx = 0; AIdx < Characters.Num(); ++AIdx)
{
	ACharacter Instigator = Characters[AIdx];
	if (Instigator == nullptr)
	{
		continue;
	}

	int32 InstigatorTeam = CombatDebug::GetGenericTeamId(Instigator);
	for (int32 BIdx = AIdx + 1; BIdx < Characters.Num(); ++BIdx)
	{
		ACharacter Victim = Characters[BIdx];
		if (Victim == nullptr)
		{
			continue;
		}

		int32 VictimTeam = CombatDebug::GetGenericTeamId(Victim);
		bool bSameTeam = (InstigatorTeam >= 0 && InstigatorTeam == VictimTeam);
		bool bCanDamage = CombatDebug::CanActorDamageTarget(Instigator, Victim);
		PairsChecked += 1;

		bool bViolation = false;
		FString Reason;
		if (bSameTeam && !bFriendlyFireEnabled && bCanDamage)
		{
			bViolation = true;
			Reason = "SameTeamDamageAllowedWhileFriendlyFireDisabled";
		}
		else if (!bSameTeam && InstigatorTeam >= 0 && VictimTeam >= 0 && !bCanDamage)
		{
			bViolation = true;
			Reason = "HostileTeamsBlockedFromDealingDamage";
		}

		if (bViolation)
		{
			FJsonObject Item;
			Item.SetStringField("instigator", Instigator.GetActorNameOrLabel());
			Item.SetStringField("victim", Victim.GetActorNameOrLabel());
			Item.SetNumberField("instigatorTeam", InstigatorTeam);
			Item.SetNumberField("victimTeam", VictimTeam);
			Item.SetStringField("reason", Reason);
			Mismatches.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetBoolField("friendlyFireEnabled", bFriendlyFireEnabled);
Report.SetNumberField("pairsChecked", PairsChecked);
Report.SetNumberField("mismatchCount", Mismatches.Num());
Report.SetBoolField("passed", Mismatches.Num() == 0);
Report.SetArrayField("mismatches", Mismatches);

UE_LOGFMT(LogAngelscript, Log, "Friendly-fire audit checked {} actor pairs (FF={}, mismatches={}).", PairsChecked, bFriendlyFireEnabled, Mismatches.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
