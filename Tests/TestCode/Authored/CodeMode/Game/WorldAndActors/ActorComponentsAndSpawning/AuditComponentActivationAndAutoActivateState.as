/**
 * @version v1
 * @summary Audits UActorComponent activation states versus bAutoActivate flags to find inactive components or auto-activate mismatches.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-component-activation-and-auto-activate-state
 */
/**
 * @begin audit-component-activation-and-auto-activate-state
 * @summary Compares IsActive() and bAutoActivate across all runtime UActorComponents in the world and reports mismatches.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 ActiveCount = 0;
int32 InactiveCount = 0;
int32 AutoActivateMismatchCount = 0;
FJsonArray Mismatches;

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
		if (Comp == nullptr || Comp.IsVisualizationComponent())
		{
			continue;
		}

		bool bActive = Comp.IsActive();
		bool bAuto = Comp.bAutoActivate;

		if (bActive)
		{
			ActiveCount += 1;
		}
		else
		{
			InactiveCount += 1;
		}

		if (bAuto && !bActive)
		{
			AutoActivateMismatchCount += 1;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", Comp.GetName());
			Item.SetStringField("componentClass", Comp.GetClass().GetName());
			Item.SetBoolField("isActive", bActive);
			Item.SetBoolField("bAutoActivate", bAuto);
			Mismatches.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("activeComponentCount", ActiveCount);
Report.SetNumberField("inactiveComponentCount", InactiveCount);
Report.SetNumberField("autoActivateButInactiveCount", AutoActivateMismatchCount);
Report.SetArrayField("mismatches", Mismatches);

Log(f"Component activation audit: {ActiveCount} active, {InactiveCount} inactive, {AutoActivateMismatchCount} auto-activate mismatches.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
