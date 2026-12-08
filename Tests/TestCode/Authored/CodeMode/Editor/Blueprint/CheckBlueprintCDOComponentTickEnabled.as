/**
 * @version v1
 * @summary Audits CDO-owned UActorComponent defaults across Actor Blueprints for components with PrimaryComponentTick enabled by default.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BlueprintClass
 *
 * check-blueprint-cdo-component-tick-enabled
 */
/**
 * @begin check-blueprint-cdo-component-tick-enabled
 * @summary Enumerates UActorComponent instances on Actor Blueprint CDOs and reports components starting with tick enabled.
 * @topic CodeMode
 */
TArray<UObject> ActorCDOs;
IAssetRegistry::GetBlueprintCDOsByParentClass(AActor::StaticClass(), ActorCDOs);

FJsonArray TickingComponents;
int32 TotalComponents = 0;

for (int32 ActorIndex = 0; ActorIndex < ActorCDOs.Num(); ++ActorIndex)
{
	AActor ActorCDO = Cast<AActor>(ActorCDOs[ActorIndex]);
	if (ActorCDO == nullptr)
	{
		continue;
	}

	TArray<UActorComponent> Components;
	ActorCDO.GetComponentsByClass(Components);
	for (int32 CompIndex = 0; CompIndex < Components.Num(); ++CompIndex)
	{
		UActorComponent Comp = Components[CompIndex];
		if (Comp == nullptr)
		{
			continue;
		}

		TotalComponents += 1;
		if (Comp.IsComponentTickEnabled())
		{
			FJsonObject Entry;
			Entry.SetStringField("actorClass", ActorCDO.GetClass().GetPathName());
			Entry.SetStringField("componentName", Comp.GetName().ToString());
			Entry.SetStringField("componentClass", Comp.GetClass().GetName().ToString());
			Entry.SetNumberField("tickInterval", Comp.GetComponentTickInterval());
			TickingComponents.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedBlueprintCDOs", ActorCDOs.Num());
Report.SetNumberField("totalCDOComponents", TotalComponents);
Report.SetNumberField("defaultTickingComponents", TickingComponents.Num());
Report.SetArrayField("tickingComponents", TickingComponents);

UE_LOGFMT(LogAngelscript, Log, "Scanned {} CDO components across {} Blueprints; {} start with tick enabled.", TotalComponents, ActorCDOs.Num(), TickingComponents.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
