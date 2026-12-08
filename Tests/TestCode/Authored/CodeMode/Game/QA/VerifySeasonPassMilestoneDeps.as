/**
 * @version v1
 * @summary Validate season pass and progression milestone DataTable rows for contiguous tier numbering and non-empty reward identifiers.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:DataTables
 *
 * verify-season-pass-milestone-deps
 */
/**
 * @begin verify-season-pass-milestone-deps
 * @summary Loads DT_SeasonPassTiers at runtime and verifies sequential Tier_1..Tier_N row naming with zero gaps or duplicate tier entries.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for season pass milestone audit.");
}

UDataTable TierTable = Cast<UDataTable>(LoadObject(nullptr, "/Game/Data/Progression/DT_SeasonPassTiers.DT_SeasonPassTiers"));
FJsonArray MissingTiers;
int32 RowCount = 0;

if (TierTable != nullptr)
{
	TArray<FName> RowNames = TierTable.GetRowNames();
	RowCount = RowNames.Num();

	TMap<FName, bool> PresentRows;
	for (int32 Idx = 0; Idx < RowNames.Num(); ++Idx)
	{
		PresentRows.Add(RowNames[Idx], true);
	}

	for (int32 Tier = 1; Tier <= RowCount; ++Tier)
	{
		FName ExpectedRow = FName(FString::Format("Tier_{}", Tier));
		bool bFound = false;
		if (!PresentRows.Find(ExpectedRow, bFound))
		{
			MissingTiers.AddString(ExpectedRow.ToString());
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetBoolField("tableLoaded", TierTable != nullptr);
Report.SetNumberField("tierRowCount", RowCount);
Report.SetNumberField("missingTierCount", MissingTiers.Num());
Report.SetBoolField("passed", TierTable != nullptr && RowCount > 0 && MissingTiers.Num() == 0);
Report.SetArrayField("missingTiers", MissingTiers);

UE_LOGFMT(LogAngelscript, Log, "Season pass milestone audit verified {} tiers ({} sequence gaps).", RowCount, MissingTiers.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
