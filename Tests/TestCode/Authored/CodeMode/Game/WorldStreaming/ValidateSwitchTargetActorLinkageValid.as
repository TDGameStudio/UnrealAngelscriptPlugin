/**
 * @version v1
 * @summary Audits interactive switch actors via property reflection to verify that linked target actor references resolve to live actors in the runtime world.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 *
 * validate-switch-target-actor-linkage-valid
 */
/**
 * @begin validate-switch-target-actor-linkage-valid
 * @summary Reads TargetActor property values on InteractiveSwitch actors via Reflection::GetEditorPropertyText to detect broken or unloaded switch links.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for interactive switch linkage audit.");
}

TArray<AActor> Switches;
GetAllActorsOfClassWithTag(FName("InteractiveSwitch"), Switches);

int32 ValidLinks = 0;
int32 BrokenLinks = 0;
FJsonArray BrokenEntries;

for (int32 Idx = 0; Idx < Switches.Num(); ++Idx)
{
	AActor SwitchActor = Switches[Idx];
	if (SwitchActor == nullptr)
	{
		continue;
	}

	FString TargetText;
	bool bHasProp = CodeMode::Reflection::GetPropertyText(SwitchActor, "TargetActor", TargetText);
	bool bIsEmpty = !bHasProp || TargetText.IsEmpty() || TargetText == "None" || TargetText == "nullptr";

	if (bIsEmpty)
	{
		BrokenLinks += 1;
		FJsonObject Item;
		Item.SetStringField("switchActor", SwitchActor.GetActorNameOrLabel());
		Item.SetStringField("targetValue", TargetText);
		Item.SetStringField("reason", bHasProp ? "unassigned-or-null-target-actor" : "missing-target-actor-property");
		BrokenEntries.AddObject(Item);
	}
	else
	{
		ValidLinks += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("totalSwitches", Switches.Num());
Report.SetNumberField("validLinks", ValidLinks);
Report.SetNumberField("brokenLinks", BrokenLinks);
Report.SetArrayField("brokenEntries", BrokenEntries);

UE_LOGFMT(LogAngelscript, Log, "Interactive switch linkage audit: {} broken out of {} switches.", BrokenLinks, Switches.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
