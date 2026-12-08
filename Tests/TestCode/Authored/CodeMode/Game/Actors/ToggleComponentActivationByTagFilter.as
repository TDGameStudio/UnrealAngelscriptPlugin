/**
 * @version v1
 * @summary Batch-toggles activation state on UActorComponents carrying a specific component tag across the active world.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * toggle-component-activation-by-tag-filter
 */
/**
 * @begin toggle-component-activation-by-tag-filter
 * @summary Finds every UActorComponent matching ComponentHasTag(n"ToggleableEffect") and deactivates active ones or activates inactive ones.
 * @topic CodeMode
 */
FName TargetComponentTag = FName("ToggleableEffect");

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 ActivatedCount = 0;
int32 DeactivatedCount = 0;
FJsonArray ToggledList;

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
		if (Comp == nullptr || !Comp.ComponentHasTag(TargetComponentTag))
		{
			continue;
		}

		bool bWasActive = Comp.IsActive();
		if (bWasActive)
		{
			Comp.Deactivate();
			DeactivatedCount += 1;
		}
		else
		{
			Comp.Activate(true);
			ActivatedCount += 1;
		}

		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("component", FString::Format("{}", Comp.GetName()));
		Item.SetBoolField("wasActive", bWasActive);
		Item.SetBoolField("nowActive", Comp.IsActive());
		ToggledList.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("componentTag", FString::Format("{}", TargetComponentTag));
Report.SetNumberField("activatedCount", ActivatedCount);
Report.SetNumberField("deactivatedCount", DeactivatedCount);
Report.SetArrayField("toggledComponents", ToggledList);

UE_LOGFMT(LogAngelscript, Log, "Toggled {} components tagged '{}' (activated={}, deactivated={}).", ToggledList.Num(), TargetComponentTag, ActivatedCount, DeactivatedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
