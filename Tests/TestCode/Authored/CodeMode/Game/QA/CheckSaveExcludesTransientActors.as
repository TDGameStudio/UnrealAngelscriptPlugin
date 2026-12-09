/**
 * @summary Check that checkpoint save-marked actors exclude transient, editor-only, or pending-kill objects before serialization runs.
 * @topic CodeMode, GameHost, Game, QA, CodeModeGame, Status:PendingBind, Fixture:RuntimeGameWorld, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:ClangAutoBind, Cap:FPropertyBridge
 */

/**
 * @begin check-save-excludes-transient-actors
 * @summary Audits all Saveable tagged actors in the active world to catch RF_Transient or hidden-destroyed objects accidentally registered for save capture.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for checkpoint transient actor exclusion audit.");
}

TArray<AActor> SaveableActors;
GetAllActorsOfClassWithTag(FName("Saveable"), SaveableActors);

FJsonArray InvalidEntries;

for (int32 Idx = 0; Idx < SaveableActors.Num(); ++Idx)
{
	AActor Actor = SaveableActors[Idx];
	if (Actor == nullptr)
	{
		continue;
	}

	bool bIsTransient = Actor.IsTransient();
	bool bPendingDestroy = SaveGameDebug::IsActorPendingDestroy(Actor);
	bool bHasZeroScale = Actor.GetActorScale3D().SizeSquared() < 0.0001;

	if (bIsTransient || bPendingDestroy || bHasZeroScale)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("class", Actor.GetClass().GetName());
		Item.SetBoolField("isTransient", bIsTransient);
		Item.SetBoolField("pendingDestroy", bPendingDestroy);
		Item.SetBoolField("degenerateScale", bHasZeroScale);
		InvalidEntries.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("saveableActorCount", SaveableActors.Num());
Report.SetNumberField("invalidEntryCount", InvalidEntries.Num());
Report.SetBoolField("passed", InvalidEntries.Num() == 0);
Report.SetArrayField("invalidEntries", InvalidEntries);

UE_LOGFMT(LogAngelscript, Log, "Checkpoint save exclusion audit checked {} saveable actors ({} transient/invalid).", SaveableActors.Num(), InvalidEntries.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
