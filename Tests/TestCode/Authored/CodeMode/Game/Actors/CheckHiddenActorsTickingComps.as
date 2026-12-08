/**
 * @version v1
 * @summary Detects hidden actors that still have actor ticking or active ticking components enabled, highlighting wasted per-frame CPU work.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-hidden-actors-ticking-comps
 */
/**
 * @begin check-hidden-actors-ticking-comps
 * @summary Scans all actors where IsHidden() is true and checks whether IsActorTickEnabled() or any UActorComponent tick remains active.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 HiddenActorCount = 0;
FJsonArray WastefulHiddenActors;

for (int32 ActorIndex = 0; ActorIndex < AllActors.Num(); ++ActorIndex)
{
	AActor Actor = AllActors[ActorIndex];
	if (Actor == nullptr || !Actor.IsHidden())
	{
		continue;
	}

	HiddenActorCount += 1;
	bool bActorTick = Actor.IsActorTickEnabled();
	int32 TickingCompCount = 0;

	TArray<UActorComponent> Comps;
	Actor.GetComponentsByClass(Comps);
	for (int32 CompIndex = 0; CompIndex < Comps.Num(); ++CompIndex)
	{
		UActorComponent Comp = Comps[CompIndex];
		if (Comp != nullptr && Comp.IsComponentTickEnabled())
		{
			TickingCompCount += 1;
		}
	}

	if (bActorTick || TickingCompCount > 0)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("class", FString::Format("{}", Actor.GetClass().GetName()));
		Item.SetBoolField("actorTickEnabled", bActorTick);
		Item.SetNumberField("tickingComponentCount", TickingCompCount);
		WastefulHiddenActors.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedActors", AllActors.Num());
Report.SetNumberField("hiddenActorCount", HiddenActorCount);
Report.SetNumberField("hiddenButTickingCount", WastefulHiddenActors.Num());
Report.SetArrayField("hiddenButTickingActors", WastefulHiddenActors);

UE_LOGFMT(LogAngelscript, Log, "Found {} hidden actors (out of {}) still ticking actors or components.", WastefulHiddenActors.Num(), HiddenActorCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
