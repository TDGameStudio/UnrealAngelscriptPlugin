/**
 * @version v1
 * @summary Audit all ticking actors during an active playtest to flag hidden or distant actors still ticking every frame without a throttle interval.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:TelemetryProbe
 *
 * check-actor-tick-budget-during-soak
 */
/**
 * @begin check-actor-tick-budget-during-soak
 * @summary Buckets ticking actors by PrimaryActorTick.TickInterval and flags hidden actors ticking every frame as unnecessary runtime CPU overhead.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for actor tick budget audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 TickingTotal = 0;
int32 EveryFrameTickers = 0;
int32 ThrottledTickers = 0;
FJsonArray HiddenEveryFrame;

for (int32 Idx = 0; Idx < Actors.Num(); ++Idx)
{
	AActor ActorObj = Actors[Idx];
	if (ActorObj == nullptr || !ActorObj.IsActorTickEnabled())
	{
		continue;
	}

	TickingTotal += 1;
	float Interval = (ActorObj.GetRootComponent() != nullptr ? ActorObj.GetRootComponent().GetComponentTickInterval() : 0.0f);
	if (Interval <= 0.0f)
	{
		EveryFrameTickers += 1;
		if (ActorObj.IsHidden())
		{
			FJsonObject Offender;
			Offender.SetStringField("actor", ActorObj.GetActorNameOrLabel());
			Offender.SetStringField("class", ActorObj.GetClass().GetName().ToString());
			Offender.SetNumberField("tickInterval", Interval);
			HiddenEveryFrame.AddObject(Offender);
		}
	}
	else
	{
		ThrottledTickers += 1;
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("totalActors", Actors.Num());
Report.SetNumberField("tickingActors", TickingTotal);
Report.SetNumberField("everyFrameTickers", EveryFrameTickers);
Report.SetNumberField("throttledTickers", ThrottledTickers);
Report.SetNumberField("hiddenEveryFrameCount", HiddenEveryFrame.Num());
Report.SetArrayField("hiddenEveryFrameActors", HiddenEveryFrame);

UE_LOGFMT(LogAngelscript, Log, "Actor tick budget audit: {} ticking ({} every-frame, {} hidden every-frame).", TickingTotal, EveryFrameTickers, HiddenEveryFrame.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
