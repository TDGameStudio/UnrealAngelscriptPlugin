/**
 * @version v1
 * @summary Identify runtime actors with excessive ticking component fan-out that fragment tick dispatch across six or more active components.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * inspect-component-tick-fanout
 */
/**
 * @begin inspect-component-tick-fanout
 * @summary Counts enabled ticking components on each actor and reports actors exceeding the six-component fan-out threshold.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for component tick fan-out audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 FanoutThreshold = 6;
int32 ActorsWithTickingComps = 0;
int32 HighFanoutActors = 0;
int32 PeakFanout = 0;
FJsonArray Offenders;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UActorComponent> Components;
	Actor.GetComponentsByClass(Components);

	int32 TickingCount = 0;
	int32 ZeroIntervalCount = 0;
	for (int32 CompIdx = 0; CompIdx < Components.Num(); ++CompIdx)
	{
		UActorComponent Comp = Components[CompIdx];
		if (Comp != nullptr && Comp.IsComponentTickEnabled())
		{
			TickingCount += 1;
			if (Comp.GetComponentTickInterval() <= 0.0f)
			{
				ZeroIntervalCount += 1;
			}
		}
	}

	if (TickingCount > 0)
	{
		ActorsWithTickingComps += 1;
	}
	if (TickingCount > PeakFanout)
	{
		PeakFanout = TickingCount;
	}

	if (TickingCount >= FanoutThreshold)
	{
		HighFanoutActors += 1;
		if (Offenders.Num() < 40)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("className", Actor.GetClass() != nullptr ? Actor.GetClass().GetName().ToString() : "Unknown");
			Item.SetNumberField("tickingComponents", TickingCount);
			Item.SetNumberField("zeroIntervalComponents", ZeroIntervalCount);
			Offenders.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("fanoutThreshold", FanoutThreshold);
Report.SetNumberField("actorsWithTickingComponents", ActorsWithTickingComps);
Report.SetNumberField("highFanoutActorCount", HighFanoutActors);
Report.SetNumberField("peakTickingComponentFanout", PeakFanout);
Report.SetArrayField("highFanoutActors", Offenders);

UE_LOGFMT(LogAngelscript, Log, "Component tick fan-out audit: {} actors have >= {} ticking components (peak={}).", HighFanoutActors, FanoutThreshold, PeakFanout);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
