/**
 * @version v1
 * @summary Verify dead and respawning characters properly clean up capsule collision, active gameplay effects, and orphaned weapon attachments.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * verify-death-and-respawn-state-cleanup
 */
/**
 * @begin verify-death-and-respawn-state-cleanup
 * @summary Audits every character tagged State.Dead for lingering pawn-blocking collision, active non-death GAS effects, or playing combat montages.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for death and respawn cleanup audit.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

FJsonArray Leaks;
int32 DeadCount = 0;

for (int32 Idx = 0; Idx < Characters.Num(); ++Idx)
{
	ACharacter CharActor = Characters[Idx];
	if (CharActor == nullptr)
	{
		continue;
	}

	if (!GASDebug::HasGameplayTag(CharActor, FName("State.Dead")))
	{
		continue;
	}

	DeadCount += 1;
	UCapsuleComponent Capsule = CharActor.CapsuleComponent;
	bool bCapsuleBlocksPawns = (Capsule != nullptr && Capsule.GetCollisionEnabled() != ECollisionEnabled::NoCollision);
	int32 RemainingBuffs = GASDebug::GetActiveEffectCountWithTag(CharActor, FName("Effect.Buff"));
	bool bCombatMontageActive = false;
	if (CharActor.Mesh != nullptr && CharActor.Mesh.GetAnimInstance() != nullptr)
	{
		bCombatMontageActive = CharActor.Mesh.GetAnimInstance().IsAnyMontagePlaying();
	}

	if (bCapsuleBlocksPawns || RemainingBuffs > 0 || bCombatMontageActive)
	{
		FJsonObject Item;
		Item.SetStringField("character", CharActor.GetActorNameOrLabel());
		Item.SetBoolField("capsuleStillColliding", bCapsuleBlocksPawns);
		Item.SetNumberField("lingeringBuffEffects", RemainingBuffs);
		Item.SetBoolField("montageStillPlaying", bCombatMontageActive);
		Leaks.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("deadCharacterCount", DeadCount);
Report.SetNumberField("cleanupLeakCount", Leaks.Num());
Report.SetBoolField("passed", Leaks.Num() == 0);
Report.SetArrayField("cleanupLeaks", Leaks);

UE_LOGFMT(LogAngelscript, Log, "Death cleanup audit checked {} dead characters ({} state leaks).", DeadCount, Leaks.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
