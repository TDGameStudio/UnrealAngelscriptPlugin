/**
 * @version v1
 * @summary Audit ticking UActorComponents attached to hidden runtime actors to pinpoint invisible component tick waste by component class.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-hidden-actor-component-ticks
 */
/**
 * @begin check-hidden-actor-component-ticks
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
			FString CompClass = Comp.GetClass() != nullptr ? Comp.GetClass().GetName().ToString() : "Unknown";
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
			Item.SetStringField("className", Actor.GetClass() != nullptr ? Actor.GetClass().GetName().ToString() : "Unknown");
			Item.SetBoolField("actorTickEnabled", Actor.IsActorTickEnabled());
			Item.SetNumberField("activeTickingComponents", ActiveCompTicks);
			Offenders.AddObject(Item);
		}
	}
}

FJsonObject CompClassHistogram;
TArray<FString> TickingCompByClassKeys;
TickingCompByClass.GetKeys(TickingCompByClassKeys);
for (int32 TickingCompByClassIdx = 0; TickingCompByClassIdx < TickingCompByClassKeys.Num(); ++TickingCompByClassIdx)
{
	FString CompClassName = TickingCompByClassKeys[TickingCompByClassIdx];
	int32 Count = TickingCompByClass[CompClassName];
	CompClassHistogram.SetNumberField(CompClassName, Count);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("hiddenActors", HiddenActors);
Report.SetNumberField("actorsWithTickingComponents", ActorsWithTickingComps);
Report.SetNumberField("hiddenTickingComponents", HiddenTickingComponentsTotal);
Report.SetObjectField("tickingComponentsByClass", CompClassHistogram);
Report.SetArrayField("sampleOffenders", Offenders);

if (HiddenTickingComponentsTotal > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} ticking components across {} hidden actors.", HiddenTickingComponentsTotal, ActorsWithTickingComps);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Hidden actor component tick audit clean across {} hidden actors.", HiddenActors);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
