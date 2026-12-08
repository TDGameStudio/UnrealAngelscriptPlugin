/**
 * @version v1
 * @summary Profiles UTickableWorldSubsystem tick types and CPU durations to detect unconditionally ticking or expensive subsystems.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:Subsystems
 * @topic Cap:RuntimeDeepDebug
 *
 * profile-tickable-world-subsystem-timings
 */
/**
 * @begin profile-tickable-world-subsystem-timings
 * @summary Inspects every UTickableWorldSubsystem for ETickableTickType::Always and flags subsystems exceeding frame tick budgets.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for TickableWorldSubsystem timing audit.");
}

TArray<FTickableSubsystemTiming> Timings;
SubsystemDebug::GetTickableWorldSubsystemTimings(World, Timings);

const float32 MaxTickMs = 0.5f;
int32 AlwaysTickCount = 0;
float32 TotalSubsystemTickMs = 0.0f;
FJsonArray FlaggedSubsystems;

for (int32 Index = 0; Index < Timings.Num(); ++Index)
{
	FTickableSubsystemTiming Entry = Timings[Index];
	TotalSubsystemTickMs += Entry.LastTickMs;

	if (Entry.TickTypeLabel == "Always")
	{
		AlwaysTickCount += 1;
	}

	if (Entry.LastTickMs > MaxTickMs || (Entry.bIsTickEnabled && Entry.bTicksWhenPaused))
	{
		FJsonObject Item;
		Item.SetStringField("className", Entry.ClassName);
		Item.SetStringField("tickType", Entry.TickTypeLabel);
		Item.SetNumberField("lastTickMs", Entry.LastTickMs);
		Item.SetNumberField("rollingAvgMs", Entry.RollingAvgMs);
		Item.SetBoolField("ticksWhenPaused", Entry.bTicksWhenPaused);
		FlaggedSubsystems.AddObject(Item);
		UE_LOGFMT(LogAngelscript, Warning, "TickableWorldSubsystem {} took {} ms (tickType={}).", Entry.ClassName, Entry.LastTickMs, Entry.TickTypeLabel);
	}
}

FJsonObject Report;
Report.SetNumberField("tickableSubsystemCount", Timings.Num());
Report.SetNumberField("alwaysTickCount", AlwaysTickCount);
Report.SetNumberField("totalTickMs", TotalSubsystemTickMs);
Report.SetNumberField("flaggedCount", FlaggedSubsystems.Num());
Report.SetArrayField("flaggedSubsystems", FlaggedSubsystems);

UE_LOGFMT(LogAngelscript, Log, "TickableWorldSubsystem audit: {} subsystems, total={} ms, {} flagged.", Timings.Num(), TotalSubsystemTickMs, FlaggedSubsystems.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
