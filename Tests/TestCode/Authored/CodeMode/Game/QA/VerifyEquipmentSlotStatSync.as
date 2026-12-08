/**
 * @version v1
 * @summary Verify equipped gear slot exclusivity and live attribute modifier synchronization across active characters to catch double-equip stat stacking.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * verify-equipment-slot-stat-sync
 */
/**
 * @begin verify-equipment-slot-stat-sync
 * @summary Inspects equipped item GUIDs per character via InventoryDebug to detect one item occupying multiple slots or armor bonus desync against GAS attributes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for equipment slot exclusivity audit.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

FJsonArray Issues;

for (int32 Idx = 0; Idx < Characters.Num(); ++Idx)
{
	ACharacter CharActor = Characters[Idx];
	if (CharActor == nullptr)
	{
		continue;
	}

	TArray<FName> SlotNames;
	TArray<FString> EquippedGuids;
	TArray<double> SlotArmorBonuses;
	InventoryDebug::GetEquippedGearSlots(CharActor, SlotNames, EquippedGuids, SlotArmorBonuses);

	TMap<FString, int32> SeenGuids;
	bool bDuplicateSlotItem = false;
	double ExpectedArmorBonus = 0.0;

	for (int32 SIdx = 0; SIdx < SlotNames.Num(); ++SIdx)
	{
		FString Guid = EquippedGuids[SIdx];
		if (Guid.IsEmpty())
		{
			continue;
		}

		ExpectedArmorBonus += SlotArmorBonuses[SIdx];
		int32 Count = 0;
		if (SeenGuids.Find(Guid, Count))
		{
			bDuplicateSlotItem = true;
			SeenGuids.Add(Guid, Count + 1);
		}
		else
		{
			SeenGuids.Add(Guid, 1);
		}
	}

	double LiveEquipmentArmor = GASDebug::GetAttributeBonusFromSource(CharActor, FName("Combat.Armor"), FName("Source.Equipment"));
	bool bStatDesync = FMath::Abs(LiveEquipmentArmor - ExpectedArmorBonus) > 0.1;

	if (bDuplicateSlotItem || bStatDesync)
	{
		FJsonObject Item;
		Item.SetStringField("character", CharActor.GetActorNameOrLabel());
		Item.SetBoolField("duplicateEquippedGuid", bDuplicateSlotItem);
		Item.SetNumberField("expectedArmorBonus", ExpectedArmorBonus);
		Item.SetNumberField("liveEquipmentArmorBonus", LiveEquipmentArmor);
		Item.SetBoolField("statDesync", bStatDesync);
		Issues.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("issueCount", Issues.Num());
Report.SetBoolField("passed", Issues.Num() == 0);
Report.SetArrayField("issues", Issues);

UE_LOGFMT(LogAngelscript, Log, "Equipment exclusivity audit checked {} characters ({} slot/stat issues).", Characters.Num(), Issues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
