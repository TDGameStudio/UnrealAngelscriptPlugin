/**
 * @version v1
 * @summary Scans all runtime AIControllers to detect orphaned unpossessed controllers leaked after pawn destruction.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:AIController
 *
 * audit-orphan-unpossessed-ai-controllers
 */
/**
 * @begin audit-orphan-unpossessed-ai-controllers
 * @summary Lists every AAIController in the current world whose GetPawn() is nullptr and checks whether its brain is still running.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for orphan AIController audit.");
}

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

FJsonArray OrphanControllers;
int32 PossessedCount = 0;

for (int32 Index = 0; Index < Controllers.Num(); ++Index)
{
	AAIController AI = Controllers[Index];
	if (AI == nullptr)
	{
		continue;
	}

	if (AI.GetPawn() != nullptr)
	{
		PossessedCount += 1;
		continue;
	}

	UBrainComponent Brain = AI.GetBrainComponent();
	bool bBrainRunning = (Brain != nullptr && Brain.IsRunning());

	FJsonObject Entry;
	Entry.SetStringField("controller", AI.GetActorNameOrLabel());
	Entry.SetStringField("class", AI.GetClass().GetName());
	Entry.SetBoolField("tickEnabled", AI.IsActorTickEnabled());
	Entry.SetBoolField("brainStillRunning", bBrainRunning);
	Entry.SetNumberField("lifeSpan", AI.GetLifeSpan());
	OrphanControllers.AddObject(Entry);
	Warning(f"Orphan AIController {AI.GetActorNameOrLabel()} has no possessed pawn (brainRunning={bBrainRunning}).");
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("totalAIControllers", Controllers.Num());
Report.SetNumberField("possessedCount", PossessedCount);
Report.SetNumberField("orphanCount", OrphanControllers.Num());
Report.SetArrayField("orphanControllers", OrphanControllers);

Log(f"Orphan AIController audit: {OrphanControllers.Num()} unpossessed controllers out of {Controllers.Num()} total.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
