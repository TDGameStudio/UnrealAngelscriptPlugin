/**
 * @version v1
 * @summary Detects active SmartObject slots whose entrance transforms fail to project onto the runtime NavMesh.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:SmartObjects
 *
 * detect-smart-object-slots-off-nav-mesh
 */
/**
 * @begin detect-smart-object-slots-off-nav-mesh
 * @summary Projects every registered SmartObject slot world location onto UNavigationSystemV1 and flags unreachable slots.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for SmartObject NavMesh reachability audit.");
}

USmartObjectSubsystem SOSubsystem = SmartObjectDebug::GetSubsystem(World);
if (SOSubsystem == nullptr)
{
	Throw("USmartObjectSubsystem is not active in the current world.");
}

TArray<FSmartObjectSlotTransformInfo> Slots;
SmartObjectDebug::GetAllSlotTransforms(SOSubsystem, Slots);

const FVector ProjectionExtent = FVector(100.0, 100.0, 200.0);
FJsonArray OffNavSlots;

for (int32 Index = 0; Index < Slots.Num(); ++Index)
{
	FSmartObjectSlotTransformInfo Slot = Slots[Index];
	if (!Slot.bIsEnabled)
	{
		continue;
	}

	FVector ProjectedLocation = FVector::ZeroVector;
	bool bOnNavMesh = NavDebug::ProjectPointToNavigation(World, Slot.WorldLocation, ProjectionExtent, ProjectedLocation);
	if (!bOnNavMesh)
	{
		FJsonObject Item;
		Item.SetStringField("ownerActor", Slot.OwnerActorName);
		Item.SetNumberField("slotIndex", Slot.SlotIndex);
		Item.SetNumberField("x", Slot.WorldLocation.X);
		Item.SetNumberField("y", Slot.WorldLocation.Y);
		Item.SetNumberField("z", Slot.WorldLocation.Z);
		OffNavSlots.AddObject(Item);
		UE_LOGFMT(LogAngelscript, Warning, "SmartObject slot {}[{}] is off NavMesh at ({}, {}, {}).", Slot.OwnerActorName, Slot.SlotIndex, Slot.WorldLocation.X, Slot.WorldLocation.Y, Slot.WorldLocation.Z);
	}
}

FJsonObject Report;
Report.SetNumberField("checkedSlots", Slots.Num());
Report.SetNumberField("offNavMeshCount", OffNavSlots.Num());
Report.SetArrayField("offNavMeshSlots", OffNavSlots);

UE_LOGFMT(LogAngelscript, Log, "SmartObject NavMesh audit: {} unreachable slots out of {} checked.", OffNavSlots.Num(), Slots.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
