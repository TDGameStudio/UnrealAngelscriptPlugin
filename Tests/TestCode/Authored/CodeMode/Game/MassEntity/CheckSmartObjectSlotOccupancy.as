/**
 * @summary Audits USmartObjectSubsystem slot occupancy across Free, Claimed, Occupied, and Disabled states in the active world.
 * @topic CodeMode, GameHost, Game, MassEntity, CodeModeGame, Status:PendingBind, Fixture:RuntimeGameWorld, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:ClangAutoBind, Cap:SmartObjects
 */

/**
 * @begin check-smart-object-slot-occupancy
 * @summary Tallies all registered SmartObject slots by runtime state and flags worlds approaching slot saturation.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for SmartObject slot occupancy audit.");
}

USmartObjectSubsystem SOSubsystem = SmartObjectDebug::GetSubsystem(World);
if (SOSubsystem == nullptr)
{
	Throw("USmartObjectSubsystem is not initialized in the current world.");
}

FSmartObjectOccupancySummary Summary = SmartObjectDebug::GetSlotOccupancySummary(SOSubsystem);

int32 EnabledSlots = Summary.FreeSlotCount + Summary.ClaimedSlotCount + Summary.OccupiedSlotCount;
float32 UtilizationRatio = EnabledSlots > 0
	? float32(Summary.ClaimedSlotCount + Summary.OccupiedSlotCount) / float32(EnabledSlots)
	: 0.0f;

bool bNearSaturation = EnabledSlots > 0 && UtilizationRatio > 0.85f;
if (bNearSaturation)
{
	UE_LOGFMT(LogAngelscript, Warning, "SmartObject slot utilization is at {}% ({} occupied, {} claimed).", UtilizationRatio * 100.0f, Summary.OccupiedSlotCount, Summary.ClaimedSlotCount);
}

FJsonObject Report;
Report.SetNumberField("registeredObjects", Summary.RegisteredObjectCount);
Report.SetNumberField("totalSlots", Summary.TotalSlotCount);
Report.SetNumberField("freeSlots", Summary.FreeSlotCount);
Report.SetNumberField("claimedSlots", Summary.ClaimedSlotCount);
Report.SetNumberField("occupiedSlots", Summary.OccupiedSlotCount);
Report.SetNumberField("disabledSlots", Summary.DisabledSlotCount);
Report.SetNumberField("utilizationRatio", UtilizationRatio);
Report.SetBoolField("nearSaturation", bNearSaturation);

UE_LOGFMT(LogAngelscript, Log, "SmartObject occupancy: {} free, {} claimed, {} occupied, {} disabled.", Summary.FreeSlotCount, Summary.ClaimedSlotCount, Summary.OccupiedSlotCount, Summary.DisabledSlotCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
