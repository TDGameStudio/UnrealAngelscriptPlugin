/**
 * @version v1
 * @summary Audit all runtime actor components ticking every frame with zero tick interval, grouped by component class.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * list-every-frame-tick-comps-by-type
 */
/**
 * @begin list-every-frame-tick-comps-by-type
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
		if (Comp.GetComponentTickInterval() <= 0.0f)
		{
			ZeroIntervalComponents += 1;
			FString CompClass = Comp.GetClass() != nullptr ? Comp.GetClass().GetName().ToString() : "Unknown";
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
TArray<FString> ZeroIntervalByClassKeys;
ZeroIntervalByClass.GetKeys(ZeroIntervalByClassKeys);
for (int32 ZeroIntervalByClassIdx = 0; ZeroIntervalByClassIdx < ZeroIntervalByClassKeys.Num(); ++ZeroIntervalByClassIdx)
{
	FString Key = ZeroIntervalByClassKeys[ZeroIntervalByClassIdx];
	int32 Value = ZeroIntervalByClass[Key];
	if (Value >= 15)
	{
		FJsonObject Item;
		Item.SetStringField("componentClass", Key);
		Item.SetNumberField("everyFrameCount", Value);
		HotComponentClasses.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("totalComponents", TotalComponents);
Report.SetNumberField("tickingComponents", TickingComponents);
Report.SetNumberField("zeroIntervalComponents", ZeroIntervalComponents);
Report.SetNumberField("uniqueTickingComponentClasses", ZeroIntervalByClass.Num());
Report.SetArrayField("hotComponentClasses", HotComponentClasses);

UE_LOGFMT(LogAngelscript, Log, "Component tick census: {} zero-interval ticking out of {} total components.", ZeroIntervalComponents, TotalComponents);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
