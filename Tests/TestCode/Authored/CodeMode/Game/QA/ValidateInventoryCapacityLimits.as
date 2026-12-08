/**
 * @version v1
 * @summary Audit carried inventory weight and occupied slot totals against declared capacity limits on all live characters to detect encumbrance drift.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * validate-inventory-capacity-limits
 */
/**
 * @begin validate-inventory-capacity-limits
 * @summary Recomputes summed item weights and occupied slots per character via InventoryDebug and flags mismatches against cached totals or slot limits.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for inventory weight and slot capacity audit.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

FJsonArray DriftEntries;

for (int32 Idx = 0; Idx < Characters.Num(); ++Idx)
{
	ACharacter CharActor = Characters[Idx];
	if (CharActor == nullptr)
	{
		continue;
	}

	double CachedWeight = InventoryDebug::GetCachedTotalWeight(CharActor);
	double RecomputedWeight = InventoryDebug::ComputeExactTotalWeight(CharActor);
	double MaxCarryWeight = InventoryDebug::GetMaxCarryWeight(CharActor);
	int32 UsedSlots = InventoryDebug::GetUsedSlotCount(CharActor);
	int32 MaxSlots = InventoryDebug::GetMaxSlotCount(CharActor);

	bool bWeightDrift = FMath::Abs(CachedWeight - RecomputedWeight) > 0.05;
	bool bNegativeWeight = RecomputedWeight < -0.001 || CachedWeight < -0.001;
	bool bSlotOverflow = MaxSlots > 0 && UsedSlots > MaxSlots;
	bool bSevereOverweight = MaxCarryWeight > 0.0 && RecomputedWeight > (MaxCarryWeight * 1.5);

	if (bWeightDrift || bNegativeWeight || bSlotOverflow || bSevereOverweight)
	{
		FJsonObject Item;
		Item.SetStringField("character", CharActor.GetActorNameOrLabel());
		Item.SetNumberField("cachedWeight", CachedWeight);
		Item.SetNumberField("recomputedWeight", RecomputedWeight);
		Item.SetNumberField("maxCarryWeight", MaxCarryWeight);
		Item.SetNumberField("usedSlots", UsedSlots);
		Item.SetNumberField("maxSlots", MaxSlots);
		Item.SetBoolField("weightCacheDrift", bWeightDrift);
		Item.SetBoolField("slotOverflow", bSlotOverflow);
		DriftEntries.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("driftCount", DriftEntries.Num());
Report.SetBoolField("passed", DriftEntries.Num() == 0);
Report.SetArrayField("driftEntries", DriftEntries);

UE_LOGFMT(LogAngelscript, Log, "Inventory capacity audit checked {} characters ({} weight/slot anomalies).", Characters.Num(), DriftEntries.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
