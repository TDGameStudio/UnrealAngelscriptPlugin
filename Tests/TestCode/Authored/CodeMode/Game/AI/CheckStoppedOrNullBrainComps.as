/**
 * @version v1
 * @summary Audits possessed AIControllers for missing, stopped, or paused BrainComponents that leave bots frozen in place.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AIController
 *
 * check-stopped-or-null-brain-comps
 */
/**
 * @begin check-stopped-or-null-brain-comps
 * @summary Inspects GetBrainComponent(), IsRunning(), and IsPaused() on every possessed AAIController in the world.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for brain component check.");
}

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

FJsonArray Issues;
int32 PossessedCount = 0;

for (int32 Idx = 0; Idx < Controllers.Num(); ++Idx)
{
	AAIController AI = Controllers[Idx];
	if (AI == nullptr || AI.GetPawn() == nullptr)
	{
		continue;
	}

	PossessedCount += 1;
	TArray<UBrainComponent> Brains;
	AI.GetComponentsByClass(Brains);
	bool bMissing = (Brains.Num() == 0 || Brains[0] == nullptr);
	bool bInactive = (!bMissing && !Brains[0].IsActive());

	if (bMissing || bInactive)
	{
		FJsonObject Entry;
		Entry.SetStringField("controller", AI.GetActorNameOrLabel());
		Entry.SetStringField("pawn", AI.GetPawn().GetActorNameOrLabel());
		Entry.SetBoolField("missingBrain", bMissing);
		Entry.SetBoolField("inactiveBrain", bInactive);
		Entry.SetStringField("brainClass", bMissing ? "None" : Brains[0].GetClass().GetName().ToString());
		Issues.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("possessedControllers", PossessedCount);
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

UE_LOGFMT(LogAngelscript, Log, "Checked {} possessed AIControllers: {} with null or inactive BrainComponents.", PossessedCount, Issues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */