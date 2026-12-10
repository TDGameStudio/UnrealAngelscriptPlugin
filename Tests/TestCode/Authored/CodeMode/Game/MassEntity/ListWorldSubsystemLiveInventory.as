/**
 * @summary Enumerates all live UWorldSubsystem instances in the current UWorld and reports tickability and memory footprint.
 * @topic CodeMode, GameTest, Game, MassEntity, CodeModeGame, Status:PendingBind, Fixture:RuntimeGameWorld, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:ClangAutoBind, Cap:Subsystems
 */

/**
 * @begin list-world-subsystem-live-inventory
 * @summary Lists every initialized UWorldSubsystem in the active world, classifying tickable vs non-tickable subsystems.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for WorldSubsystem inventory audit.");
}

TArray<FWorldSubsystemInfo> Subsystems;
SubsystemDebug::GetWorldSubsystems(World, Subsystems);

int32 TickableCount = 0;
int32 UninitializedCount = 0;
FJsonArray SubsystemEntries;

for (int32 Index = 0; Index < Subsystems.Num(); ++Index)
{
	FWorldSubsystemInfo Info = Subsystems[Index];
	if (Info.bIsTickable)
	{
		TickableCount += 1;
	}
	if (!Info.bIsInitialized)
	{
		UninitializedCount += 1;
		UE_LOGFMT(LogAngelscript, Warning, "WorldSubsystem {} exists in collection but reports bIsInitialized=false.", Info.ClassName);
	}

	FJsonObject Item;
	Item.SetStringField("className", Info.ClassName);
	Item.SetStringField("moduleName", Info.OwningModuleName);
	Item.SetBoolField("isTickable", Info.bIsTickable);
	Item.SetBoolField("isInitialized", Info.bIsInitialized);
	Item.SetBoolField("doesSupportWorldType", Info.bSupportsCurrentWorldType);
	SubsystemEntries.AddObject(Item);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("totalWorldSubsystems", Subsystems.Num());
Report.SetNumberField("tickableCount", TickableCount);
Report.SetNumberField("uninitializedCount", UninitializedCount);
Report.SetArrayField("subsystems", SubsystemEntries);

UE_LOGFMT(LogAngelscript, Log, "WorldSubsystem inventory: {} active ({} tickable, {} uninitialized).", Subsystems.Num(), TickableCount, UninitializedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
