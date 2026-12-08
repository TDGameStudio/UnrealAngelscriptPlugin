/**
 * @version v1
 * @summary Scans all runtime AIControllers to detect orphaned unpossessed controllers leaked after pawn destruction.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AIController
 *
 * check-orphan-ai-controllers
 */
/**
 * @begin check-orphan-ai-controllers
 * @summary Lists every AAIController in the current world whose GetPawn() is nullptr and checks whether its brain is still running.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for orphan AIController check.");
}

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

FJsonArray Orphans;
for (int32 Idx = 0; Idx < Controllers.Num(); ++Idx)
{
	AAIController AI = Controllers[Idx];
	if (AI == nullptr || AI.GetPawn() != nullptr)
	{
		continue;
	}

	TArray<UBrainComponent> Brains;
	AI.GetComponentsByClass(Brains);
	bool bBrainActive = (Brains.Num() > 0 && Brains[0] != nullptr && Brains[0].IsActive());

	FJsonObject Entry;
	Entry.SetStringField("controller", AI.GetActorNameOrLabel());
	Entry.SetBoolField("actorTickEnabled", AI.IsActorTickEnabled());
	Entry.SetBoolField("brainActive", bBrainActive);
	Orphans.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("totalControllers", Controllers.Num());
Report.SetNumberField("orphanCount", Orphans.Num());
Report.SetArrayField("orphans", Orphans);

UE_LOGFMT(LogAngelscript, Log, "Checked {} AIControllers: {} unpossessed orphans.", Controllers.Num(), Orphans.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */