/**
 * @version v1
 * @summary Audits component tick enablement and tick intervals across the world to surface unthrottled per-frame ticking components.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * profile-component-tick-intervals
 */
/**
 * @begin profile-component-tick-intervals
 * @summary Scans all UActorComponents for IsComponentTickEnabled and PrimaryComponentTick.TickInterval to separate every-frame tickers from throttled tickers.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 TotalComponents = 0;
int32 TickingComponents = 0;
int32 UnthrottledTickers = 0;
int32 ThrottledTickers = 0;
FJsonArray EveryFrameList;

for (int32 ActorIndex = 0; ActorIndex < AllActors.Num(); ++ActorIndex)
{
	AActor Actor = AllActors[ActorIndex];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UActorComponent> Comps;
	Actor.GetComponentsByClass(Comps);
	for (int32 CompIndex = 0; CompIndex < Comps.Num(); ++CompIndex)
	{
		UActorComponent Comp = Comps[CompIndex];
		if (Comp == nullptr)
		{
			continue;
		}

		TotalComponents += 1;
		if (!Comp.IsComponentTickEnabled())
		{
			continue;
		}

		TickingComponents += 1;
		float32 Interval = Comp.GetComponentTickInterval();
		if (Interval <= 0.0)
		{
			UnthrottledTickers += 1;
			if (EveryFrameList.Num() < 50)
			{
				FJsonObject Item;
				Item.SetStringField("actor", Actor.GetActorNameOrLabel());
				Item.SetStringField("component", FString::Format("{}", Comp.GetName()));
				Item.SetStringField("componentClass", FString::Format("{}", Comp.GetClass().GetName()));
				Item.SetNumberField("tickInterval", Interval);
				EveryFrameList.AddObject(Item);
			}
		}
		else
		{
			ThrottledTickers += 1;
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalComponents", TotalComponents);
Report.SetNumberField("tickingComponents", TickingComponents);
Report.SetNumberField("unthrottledEveryFrameCount", UnthrottledTickers);
Report.SetNumberField("throttledTickerCount", ThrottledTickers);
Report.SetArrayField("sampleUnthrottledComponents", EveryFrameList);

UE_LOGFMT(LogAngelscript, Log, "Component tick audit: {}/{} ticking ({} every-frame, {} throttled).", TickingComponents, TotalComponents, UnthrottledTickers, ThrottledTickers);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
