/**
 * @version v1
 * @summary Cross-check quest reward DataTable row identifiers against the master item DataTable to ensure all quest rewards reference valid items.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:DataTables
 *
 * check-quest-reward-table-item-references
 */
/**
 * @begin check-quest-reward-table-item-references
 * @summary Loads DT_QuestRewards and DT_MasterItems at runtime and verifies every reward row key maps cleanly into the master item table without missing entries.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for quest reward table cross-check.");
}

UDataTable RewardTable = Cast<UDataTable>(LoadObject(nullptr, "/Game/Data/Quests/DT_QuestRewards.DT_QuestRewards"));
UDataTable ItemTable = Cast<UDataTable>(LoadObject(nullptr, "/Game/Data/Economy/DT_MasterItems.DT_MasterItems"));

FJsonArray MissingReferences;
int32 RewardRowCount = 0;
int32 MasterItemCount = 0;

if (RewardTable != nullptr && ItemTable != nullptr)
{
	TArray<FName> ItemRows = ItemTable.GetRowNames();
	MasterItemCount = ItemRows.Num();
	TMap<FName, bool> ValidItems;
	for (int32 IIdx = 0; IIdx < ItemRows.Num(); ++IIdx)
	{
		ValidItems.Add(ItemRows[IIdx], true);
	}

	TArray<FName> RewardRows = RewardTable.GetRowNames();
	RewardRowCount = RewardRows.Num();
	for (int32 RIdx = 0; RIdx < RewardRows.Num(); ++RIdx)
	{
		FString RowNameStr = RewardRows[RIdx].ToString();
		if (RowNameStr.StartsWith("Item_"))
		{
			FName ItemKey = FName(RowNameStr.RightChop(5));
			bool bExists = false;
			if (!ValidItems.Find(ItemKey, bExists))
			{
				FJsonObject Item;
				Item.SetStringField("rewardRow", RowNameStr);
				Item.SetStringField("missingItemKey", ItemKey.ToString());
				MissingReferences.AddObject(Item);
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetBoolField("rewardTableLoaded", RewardTable != nullptr);
Report.SetBoolField("itemTableLoaded", ItemTable != nullptr);
Report.SetNumberField("rewardRowCount", RewardRowCount);
Report.SetNumberField("masterItemCount", MasterItemCount);
Report.SetNumberField("missingReferenceCount", MissingReferences.Num());
Report.SetBoolField("passed", RewardTable != nullptr && ItemTable != nullptr && MissingReferences.Num() == 0);
Report.SetArrayField("missingReferences", MissingReferences);

UE_LOGFMT(LogAngelscript, Log, "Quest reward cross-check inspected {} reward rows against {} items ({} missing).", RewardRowCount, MasterItemCount, MissingReferences.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
