/**
 * @version v1
 * @summary Audits UGameInstanceSubsystem live inventory to verify singleton lifetime health and detect unexpected subsystem states.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:Subsystems
 *
 * list-game-instance-subsystem-inventory
 */
/**
 * @begin list-game-instance-subsystem-inventory
 * @summary Enumerates all UGameInstanceSubsystem instances owned by the active UGameInstance and checks outer integrity and counts.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for GameInstanceSubsystem inventory audit.");
}

TArray<FGameInstanceSubsystemInfo> Subsystems;
SubsystemDebug::GetGameInstanceSubsystems(World, Subsystems);

int32 BlueprintDerivedCount = 0;
FJsonArray Anomalies;
FJsonArray Inventory;

for (int32 Index = 0; Index < Subsystems.Num(); ++Index)
{
	FGameInstanceSubsystemInfo Info = Subsystems[Index];
	if (Info.bIsBlueprintClass)
	{
		BlueprintDerivedCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("className", Info.ClassName);
	Entry.SetBoolField("isBlueprint", Info.bIsBlueprintClass);
	Entry.SetBoolField("hasValidGameInstanceOuter", Info.bHasValidGameInstanceOuter);
	Entry.SetNumberField("trackedDelegateBindings", Info.TrackedDelegateCount);
	Inventory.AddObject(Entry);

	if (!Info.bHasValidGameInstanceOuter || Info.bIsPendingKill)
	{
		Anomalies.AddObject(Entry);
		UE_LOGFMT(LogAngelscript, Warning, "GameInstanceSubsystem {} has invalid outer or pending-kill state.", Info.ClassName);
	}
}

FJsonObject Report;
Report.SetNumberField("totalGameInstanceSubsystems", Subsystems.Num());
Report.SetNumberField("blueprintDerivedCount", BlueprintDerivedCount);
Report.SetNumberField("anomalyCount", Anomalies.Num());
Report.SetArrayField("anomalies", Anomalies);
Report.SetArrayField("inventory", Inventory);

UE_LOGFMT(LogAngelscript, Log, "GameInstanceSubsystem audit: {} active ({} BP-derived), {} anomalies.", Subsystems.Num(), BlueprintDerivedCount, Anomalies.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
