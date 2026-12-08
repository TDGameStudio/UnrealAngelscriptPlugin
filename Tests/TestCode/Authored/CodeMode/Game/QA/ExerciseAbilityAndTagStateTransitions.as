/**
 * @version v1
 * @summary Inspect active Gameplay Ability System effects via GASDebug::DumpActiveEffects across live characters to verify mutually exclusive state invariants.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * exercise-ability-and-tag-state-transitions
 */
/**
 * @begin exercise-ability-and-tag-state-transitions
 * @summary Dumps active GAS effects on every ACharacter via GASDebug::DumpActiveEffects and flags contradictory or runaway stacked gameplay effects.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for GAS ability and tag state audit.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

const int32 MaxExpectedActiveEffects = 32;
FJsonArray CharacterAudits;
int32 AnomalyCount = 0;

for (int32 Idx = 0; Idx < Characters.Num(); ++Idx)
{
	ACharacter CharActor = Characters[Idx];
	if (CharActor == nullptr)
	{
		continue;
	}

	FString ActiveEffectsJson = GASDebug::DumpActiveEffects(CharActor);
	int32 ActiveCount = GASDebug::GetActiveEffectCount(CharActor);
	bool bHasDeadAndAliveConflict = GASDebug::HasGameplayTag(CharActor, FName("State.Dead")) && GASDebug::HasGameplayTag(CharActor, FName("State.Alive"));
	bool bOverflow = ActiveCount > MaxExpectedActiveEffects;

	if (bHasDeadAndAliveConflict || bOverflow)
	{
		AnomalyCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("character", CharActor.GetActorNameOrLabel());
	Entry.SetNumberField("activeEffectCount", ActiveCount);
	Entry.SetBoolField("conflictingStateTags", bHasDeadAndAliveConflict);
	Entry.SetBoolField("effectCountOverflow", bOverflow);
	Entry.SetNumberField("dumpBytes", ActiveEffectsJson.Len());
	CharacterAudits.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("anomalyCount", AnomalyCount);
Report.SetBoolField("passed", AnomalyCount == 0);
Report.SetArrayField("characters", CharacterAudits);

UE_LOGFMT(LogAngelscript, Log, "GAS state transition audit inspected {} characters ({} anomalies).", Characters.Num(), AnomalyCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
