/**
 * @version v1
 * @summary Enumerate non-actor FTickableGameObject instances registered in the active world to expose hidden subsystem and debug tick overhead.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * list-non-actor-tickable-game-objects
 */
/**
 * @begin list-non-actor-tickable-game-objects
 * @summary Inspects FTickableGameObject entries via TickGraph::GetTickableGameObjects, classifying always-ticking and pause-enabled objects.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for FTickableGameObject audit.");
}

auto Tickables = TickGraph::GetTickableGameObjects(World);
int32 AlwaysTickCount = 0;
int32 TickWhenPausedCount = 0;
int32 DebugOrEditorNamedCount = 0;
FJsonArray TickableList;

for (int32 Idx = 0; Idx < Tickables.Num(); ++Idx)
{
	auto Obj = Tickables[Idx];
	if (Obj.bIsTickable)
	{
		AlwaysTickCount += 1;
	}
	if (Obj.bIsTickableWhenPaused)
	{
		TickWhenPausedCount += 1;
	}

	bool bLooksDebug = Obj.StatName.Contains("Debug") || Obj.StatName.Contains("Editor") || Obj.StatName.Contains("Test");
	if (bLooksDebug)
	{
		DebugOrEditorNamedCount += 1;
	}

	if (TickableList.Num() < 60)
	{
		FJsonObject Item;
		Item.SetStringField("statName", Obj.StatName);
		Item.SetStringField("tickableType", Obj.TickableTypeName);
		Item.SetBoolField("isTickable", Obj.bIsTickable);
		Item.SetBoolField("tickWhenPaused", Obj.bIsTickableWhenPaused);
		Item.SetBoolField("looksDebugOrEditor", bLooksDebug);
		TickableList.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("totalTickableGameObjects", Tickables.Num());
Report.SetNumberField("currentlyTickableCount", AlwaysTickCount);
Report.SetNumberField("tickWhenPausedCount", TickWhenPausedCount);
Report.SetNumberField("debugOrEditorNamedCount", DebugOrEditorNamedCount);
Report.SetArrayField("tickables", TickableList);

UE_LOGFMT(LogAngelscript, Log, "FTickableGameObject audit: {} registered, {} active, {} debug/editor-named.", Tickables.Num(), AlwaysTickCount, DebugOrEditorNamedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
