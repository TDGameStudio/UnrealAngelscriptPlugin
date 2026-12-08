/**
 * @version v1
 * @summary Compare current runtime ticking actor and component counts against a session-stored baseline to detect tick budget regressions.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:Profiling
 *
 * compare-tick-budget-against-session-baseline
 */
/**
 * @begin compare-tick-budget-against-session-baseline
 * @summary Records or loads ticking actor and zero-interval component baselines via CodeMode session state and reports count deltas.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for session tick budget regression comparison.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 TickingActors = 0;
int32 ZeroIntervalActors = 0;
int32 TickingComponents = 0;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	if (Actor.IsActorTickEnabled())
	{
		TickingActors += 1;
		if ((Actor.GetRootComponent() != nullptr ? Actor.GetRootComponent().GetComponentTickInterval() : 0.0f) <= 0.0f)
		{
			ZeroIntervalActors += 1;
		}
	}

	TArray<UActorComponent> Components;
	Actor.GetComponentsByClass(Components);
	for (int32 CompIdx = 0; CompIdx < Components.Num(); ++CompIdx)
	{
		if (Components[CompIdx] != nullptr && Components[CompIdx].IsComponentTickEnabled())
		{
			TickingComponents += 1;
		}
	}
}

bool bHasBaseline = CodeMode::SessionHas("TickBudget.TickingActors");
int32 BaseTickingActors = TickingActors;
int32 BaseZeroIntervalActors = ZeroIntervalActors;
int32 BaseTickingComponents = TickingComponents;
if (bHasBaseline)
{
	FJsonObject ParseA;
	if (ParseA.LoadFromString("{\"v\":" + CodeMode::SessionGet("TickBudget.TickingActors") + "}")) { BaseTickingActors = int32(ParseA.GetNumberField("v")); }
	FJsonObject ParseZ;
	if (ParseZ.LoadFromString("{\"v\":" + CodeMode::SessionGet("TickBudget.ZeroIntervalActors") + "}")) { BaseZeroIntervalActors = int32(ParseZ.GetNumberField("v")); }
	FJsonObject ParseC;
	if (ParseC.LoadFromString("{\"v\":" + CodeMode::SessionGet("TickBudget.TickingComponents") + "}")) { BaseTickingComponents = int32(ParseC.GetNumberField("v")); }
}

if (!bHasBaseline)
{
	CodeMode::SessionSet("TickBudget.TickingActors", FString::Format("{}", TickingActors));
	CodeMode::SessionSet("TickBudget.ZeroIntervalActors", FString::Format("{}", ZeroIntervalActors));
	CodeMode::SessionSet("TickBudget.TickingComponents", FString::Format("{}", TickingComponents));
}

int32 ActorDelta = TickingActors - BaseTickingActors;
int32 ZeroIntervalDelta = ZeroIntervalActors - BaseZeroIntervalActors;
int32 ComponentDelta = TickingComponents - BaseTickingComponents;

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetBoolField("comparedAgainstExistingBaseline", bHasBaseline);
Report.SetNumberField("tickingActors", TickingActors);
Report.SetNumberField("zeroIntervalActors", ZeroIntervalActors);
Report.SetNumberField("tickingComponents", TickingComponents);
Report.SetNumberField("tickingActorDelta", ActorDelta);
Report.SetNumberField("zeroIntervalActorDelta", ZeroIntervalDelta);
Report.SetNumberField("tickingComponentDelta", ComponentDelta);

UE_LOGFMT(LogAngelscript, Log, "Tick budget comparison (baselineExists={}): actors delta={}, zero-interval delta={}, comps delta={}.", bHasBaseline, ActorDelta, ZeroIntervalDelta, ComponentDelta);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
