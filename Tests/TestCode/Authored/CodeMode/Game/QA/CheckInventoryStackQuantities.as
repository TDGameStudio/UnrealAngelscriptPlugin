/**
 * @version v1
 * @summary Audit all live inventory components for zero, negative, or over-max stack counts that corrupt item slots or enable duplication bugs.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:FPropertyBridge
 *
 * check-inventory-stack-quantities
 */
/**
 * @begin check-inventory-stack-quantities
 * @summary Iterates over inventory slot arrays on live actors via InventoryDebug to flag non-positive stack quantities or stacks exceeding item MaxStackSize.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for inventory stack count audit.");
}

TArray<AActor> InventoryOwners;
GetAllActorsOfClassWithTag(FName("HasInventory"), InventoryOwners);

FJsonArray BadStacks;
int32 SlotsInspected = 0;

for (int32 Idx = 0; Idx < InventoryOwners.Num(); ++Idx)
{
	AActor Owner = InventoryOwners[Idx];
	if (Owner == nullptr)
	{
		continue;
	}

	TArray<FName> ItemIds;
	TArray<int32> Quantities;
	TArray<int32> MaxStacks;
	InventoryDebug::GetInventorySlots(Owner, ItemIds, Quantities, MaxStacks);

	for (int32 SIdx = 0; SIdx < ItemIds.Num(); ++SIdx)
	{
		SlotsInspected += 1;
		int32 Qty = Quantities[SIdx];
		int32 MaxStack = MaxStacks[SIdx];

		bool bNonPositive = Qty <= 0;
		bool bOverMax = MaxStack > 0 && Qty > MaxStack;
		bool bEmptyIdWithQty = ItemIds[SIdx] == NAME_None && Qty != 0;

		if (bNonPositive || bOverMax || bEmptyIdWithQty)
		{
			FJsonObject Item;
			Item.SetStringField("owner", Owner.GetActorNameOrLabel());
			Item.SetNumberField("slotIndex", SIdx);
			Item.SetStringField("itemId", ItemIds[SIdx].ToString());
			Item.SetNumberField("quantity", Qty);
			Item.SetNumberField("maxStack", MaxStack);
			Item.SetBoolField("nonPositiveQuantity", bNonPositive);
			Item.SetBoolField("exceedsMaxStack", bOverMax);
			BadStacks.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("ownersChecked", InventoryOwners.Num());
Report.SetNumberField("slotsInspected", SlotsInspected);
Report.SetNumberField("badStackCount", BadStacks.Num());
Report.SetBoolField("passed", BadStacks.Num() == 0);
Report.SetArrayField("badStacks", BadStacks);

UE_LOGFMT(LogAngelscript, Log, "Inventory stack audit inspected {} slots across {} owners ({} violations).", SlotsInspected, InventoryOwners.Num(), BadStacks.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
