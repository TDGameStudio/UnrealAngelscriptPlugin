/**
 * @version v1
 * @summary Validates FMassEntityHandle serial number exhaustion and free-list slot churn in FMassEntityManager.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MassEntity
 *
 * validate-mass-entity-handle-generations
 */
/**
 * @begin validate-mass-entity-handle-generations
 * @summary Inspects FMassEntityManager entity table capacity, free-list size, and high-generation serial churn.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Mass entity handle validation.");
}

UMassEntitySubsystem MassSubsystem = MassDebug::GetEntitySubsystem(World);
if (MassSubsystem == nullptr)
{
	Throw("UMassEntitySubsystem is not initialized in this world.");
}

FMassEntityTableStats TableStats = MassDebug::GetEntityTableStats(MassSubsystem);

float32 FreeSlotRatio = 0.0f;
if (TableStats.AllocatedEntitySlots > 0)
{
	FreeSlotRatio = float32(TableStats.FreeListCount) / float32(TableStats.AllocatedEntitySlots);
}

const int32 HighChurnSerialThreshold = 50000;
bool bHighFreeListFragmentation = FreeSlotRatio > 0.60f && TableStats.AllocatedEntitySlots > 4096;
bool bHighSerialChurn = TableStats.MaxObservedSerialNumber > HighChurnSerialThreshold;

if (bHighFreeListFragmentation)
{
	UE_LOGFMT(LogAngelscript, Warning, "Mass entity table has {}/{} free slots (ratio={}).", TableStats.FreeListCount, TableStats.AllocatedEntitySlots, FreeSlotRatio);
}
if (bHighSerialChurn)
{
	UE_LOGFMT(LogAngelscript, Warning, "Mass entity handle serial numbers reached {}, indicating heavy spawn/destroy churn.", TableStats.MaxObservedSerialNumber);
}

FJsonObject Report;
Report.SetNumberField("allocatedSlots", TableStats.AllocatedEntitySlots);
Report.SetNumberField("activeEntities", TableStats.ActiveEntityCount);
Report.SetNumberField("reservedEntities", TableStats.ReservedEntityCount);
Report.SetNumberField("freeListCount", TableStats.FreeListCount);
Report.SetNumberField("freeSlotRatio", FreeSlotRatio);
Report.SetNumberField("maxObservedSerial", TableStats.MaxObservedSerialNumber);
Report.SetBoolField("highFreeListFragmentation", bHighFreeListFragmentation);
Report.SetBoolField("highSerialChurn", bHighSerialChurn);

UE_LOGFMT(LogAngelscript, Log, "Mass handle audit: active={}, reserved={}, free={}.", TableStats.ActiveEntityCount, TableStats.ReservedEntityCount, TableStats.FreeListCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
