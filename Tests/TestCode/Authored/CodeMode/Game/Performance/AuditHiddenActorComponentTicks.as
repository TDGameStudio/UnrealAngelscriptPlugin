/**
 * @version v1
 * @summary Audit ticking UActorComponents attached to hidden runtime actors to pinpoint invisible component tick waste by component class.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-hidden-actor-component-ticks
 */
/**
 * @begin audit-hidden-actor-component-ticks
 * @summary Scans hidden AActors in the active world, aggregates active component ticks by component class, and samples top offending actors.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for hidden actor component tick audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

TMap<FString, int32> TickingCompByClass;
FJsonArray Offenders;
int32 HiddenActors = 0;
int32 ActorsWithTickingComps = 0;
int32 HiddenTickingComponentsTotal = 0;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr || !Actor.IsHidden())
	{
		continue;
	}

	HiddenActors += 1;
	int32 ActiveCompTicks = 0;

	TArray<UActorComponent> Components;
	Actor.GetComponentsByClass(Components);
	for (int32 CompIdx = 0; CompIdx < Components.Num(); ++CompIdx)
	{
		UActorComponent Comp = Components[CompIdx];
		if (Comp != nullptr && Comp.IsComponentTickEnabled())
		{
			ActiveCompTicks += 1;
			FString CompClass = Comp.GetClass() != nullptr ? Comp.GetClass().GetName() : "Unknown";
			int32 Prev = 0;
			TickingCompByClass.Find(CompClass, Prev);
			TickingCompByClass.Add(CompClass, Prev + 1);
		}
	}

	if (ActiveCompTicks > 0)
	{
		ActorsWithTickingComps += 1;
		HiddenTickingComponentsTotal += ActiveCompTicks;

		if (Offenders.Num() < 50)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("className", Actor.GetClass() != nullptr ? Actor.GetClass().GetName() : "Unknown");
			Item.SetBoolField("actorTickEnabled", Actor.IsActorTickEnabled());
			Item.SetNumberField("activeTickingComponents", ActiveCompTicks);
			Offenders.AddObject(Item);
		}
	}
}

FJsonObject CompClassHistogram;
for (auto CompClassName, auto Count : TickingCompByClass)
{
	CompClassHistogram.SetNumberField(CompClassName, Count);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("hiddenActors", HiddenActors);
Report.SetNumberField("actorsWithTickingComponents", ActorsWithTickingComps);
Report.SetNumberField("hiddenTickingComponents", HiddenTickingComponentsTotal);
Report.SetObjectField("tickingComponentsByClass", CompClassHistogram);
Report.SetArrayField("sampleOffenders", Offenders);

if (HiddenTickingComponentsTotal > 0)
{
	Warning(f"Found {HiddenTickingComponentsTotal} ticking components across {ActorsWithTickingComps} hidden actors.");
}
else
{
	Log(f"Hidden actor component tick audit clean across {HiddenActors} hidden actors.");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
