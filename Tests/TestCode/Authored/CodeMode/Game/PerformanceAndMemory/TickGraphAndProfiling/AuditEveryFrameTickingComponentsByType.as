/**
 * @version v1
 * @summary Audit all runtime actor components ticking every frame with zero tick interval, grouped by component class.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-every-frame-ticking-components-by-type
 */
/**
 * @begin audit-every-frame-ticking-components-by-type
 * @summary Walks every actor's UActorComponent list, counts every-frame ticking components per class, and flags hot component types.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for component tick census.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

TMap<FString, int32> ZeroIntervalByClass;
int32 TotalComponents = 0;
int32 TickingComponents = 0;
int32 ZeroIntervalComponents = 0;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UActorComponent> Components;
	Actor.GetComponentsByClass(Components);
	TotalComponents += Components.Num();

	for (int32 CompIdx = 0; CompIdx < Components.Num(); ++CompIdx)
	{
		UActorComponent Comp = Components[CompIdx];
		if (Comp == nullptr || !Comp.IsComponentTickEnabled())
		{
			continue;
		}

		TickingComponents += 1;
		if (Comp.PrimaryComponentTick.TickInterval <= 0.0f)
		{
			ZeroIntervalComponents += 1;
			FString CompClass = Comp.GetClass() != nullptr ? Comp.GetClass().GetName() : "Unknown";
			if (ZeroIntervalByClass.Contains(CompClass))
			{
				ZeroIntervalByClass[CompClass] = ZeroIntervalByClass[CompClass] + 1;
			}
			else
			{
				ZeroIntervalByClass.Add(CompClass, 1);
			}
		}
	}
}

FJsonArray HotComponentClasses;
for (auto Key, auto Value : ZeroIntervalByClass)
{
	if (Value >= 15)
	{
		FJsonObject Item;
		Item.SetStringField("componentClass", Key);
		Item.SetNumberField("everyFrameCount", Value);
		HotComponentClasses.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("totalComponents", TotalComponents);
Report.SetNumberField("tickingComponents", TickingComponents);
Report.SetNumberField("zeroIntervalComponents", ZeroIntervalComponents);
Report.SetNumberField("uniqueTickingComponentClasses", ZeroIntervalByClass.Num());
Report.SetArrayField("hotComponentClasses", HotComponentClasses);

Log(f"Component tick census: {ZeroIntervalComponents} zero-interval ticking out of {TotalComponents} total components.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
