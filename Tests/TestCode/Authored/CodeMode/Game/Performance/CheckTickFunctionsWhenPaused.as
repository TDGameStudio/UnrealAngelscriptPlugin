/**
 * @version v1
 * @summary Audit all FTickFunction entries in FTickTaskManager configured with bTickEvenWhenPaused to catch gameplay ticks leaking through pause.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-tick-functions-when-paused
 */
/**
 * @begin check-tick-functions-when-paused
 * @summary Enumerates FTickTaskManager tick functions with bTickEvenWhenPaused set and separates UI/player-controller ticks from gameplay actors.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for pause-immune tick function audit.");
}

auto TickFunctions = TickGraph::GetRegisteredTickFunctions(World);
int32 PauseImmuneTotal = 0;
int32 UnexpectedGameplayPauseTicks = 0;
FJsonArray UnexpectedEntries;

for (int32 Idx = 0; Idx < TickFunctions.Num(); ++Idx)
{
	auto Fn = TickFunctions[Idx];
	if (!Fn.bTickEnabled || !Fn.bTickEvenWhenPaused)
	{
		continue;
	}

	PauseImmuneTotal += 1;
	FString OwnerClass = Fn.OwnerClassName;
	bool bExpectedSystem = OwnerClass.Contains("PlayerController")
		|| OwnerClass.Contains("Camera")
		|| OwnerClass.Contains("HUD")
		|| OwnerClass.Contains("GameViewport")
		|| OwnerClass.Contains("Audio");

	if (!bExpectedSystem)
	{
		UnexpectedGameplayPauseTicks += 1;
		if (UnexpectedEntries.Num() < 50)
		{
			FJsonObject Item;
			Item.SetStringField("ownerName", Fn.OwnerName);
			Item.SetStringField("ownerClass", OwnerClass);
			Item.SetStringField("tickGroup", FString::Format("{}", Fn.TickGroup));
			Item.SetNumberField("tickInterval", Fn.TickInterval);
			UnexpectedEntries.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("totalRegisteredTicks", TickFunctions.Num());
Report.SetNumberField("pauseImmuneTickCount", PauseImmuneTotal);
Report.SetNumberField("unexpectedGameplayPauseTicks", UnexpectedGameplayPauseTicks);
Report.SetArrayField("unexpectedEntries", UnexpectedEntries);

UE_LOGFMT(LogAngelscript, Log, "Pause-immune tick audit: {} total bTickEvenWhenPaused, {} unexpected gameplay entries.", PauseImmuneTotal, UnexpectedGameplayPauseTicks);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
