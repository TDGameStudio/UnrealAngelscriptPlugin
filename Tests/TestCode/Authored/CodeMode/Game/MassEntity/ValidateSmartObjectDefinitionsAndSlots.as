/**
 * @version v1
 * @summary Validates runtime USmartObjectComponent instances for missing definitions, zero-slot assets, or unregistered handles.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:SmartObjects
 *
 * validate-smart-object-definitions-and-slots
 */
/**
 * @begin validate-smart-object-definitions-and-slots
 * @summary Scans all live actors owning USmartObjectComponent and flags invalid definition assets or empty slot configurations.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for SmartObject definition validation.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 ComponentCount = 0;
FJsonArray InvalidComponents;

for (int32 Index = 0; Index < Actors.Num(); ++Index)
{
	AActor Actor = Actors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<USmartObjectComponent> SOComps;
	Actor.GetComponentsByClass(SOComps);
	for (int32 CompIdx = 0; CompIdx < SOComps.Num(); ++CompIdx)
	{
		USmartObjectComponent Comp = SOComps[CompIdx];
		if (Comp == nullptr)
		{
			continue;
		}

		ComponentCount += 1;
		FSmartObjectComponentAuditInfo Info = SmartObjectDebug::InspectComponent(Comp);
		if (!Info.bHasValidDefinition || Info.SlotCount == 0 || !Info.bIsRegisteredWithSubsystem)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", Comp.GetName());
			Item.SetBoolField("hasValidDefinition", Info.bHasValidDefinition);
			Item.SetStringField("definitionName", Info.DefinitionAssetName);
			Item.SetNumberField("slotCount", Info.SlotCount);
			Item.SetBoolField("isRegistered", Info.bIsRegisteredWithSubsystem);
			InvalidComponents.AddObject(Item);
			UE_LOGFMT(LogAngelscript, Warning, "SmartObjectComponent on {} invalid: def={}, slots={}, reg={}.", Actor.GetActorNameOrLabel(), Info.bHasValidDefinition, Info.SlotCount, Info.bIsRegisteredWithSubsystem);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("checkedComponents", ComponentCount);
Report.SetNumberField("invalidComponentCount", InvalidComponents.Num());
Report.SetArrayField("invalidComponents", InvalidComponents);

UE_LOGFMT(LogAngelscript, Log, "SmartObject component validation: {} invalid out of {} components.", InvalidComponents.Num(), ComponentCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
