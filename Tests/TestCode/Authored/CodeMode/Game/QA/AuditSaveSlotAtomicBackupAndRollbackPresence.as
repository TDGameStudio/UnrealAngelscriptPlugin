/**
 * @version v1
 * @summary Audit save slot atomic backup presence and detect lingering temporary write artifacts that indicate interrupted save operations.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:FileIO
 *
 * audit-save-slot-atomic-backup-and-rollback-presence
 */
/**
 * @begin audit-save-slot-atomic-backup-and-rollback-presence
 * @summary Checks primary save files against their paired .bak rollback copies and flags orphaned .tmp files left behind by crashed atomic writes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for save slot atomic backup audit.");
}

FString SaveDir = FPaths::ProjectSavedDir() + "SaveGames/";
TArray<FString> SlotBases;
SlotBases.Add("AutoSave_0");
SlotBases.Add("ManualSlot_1");
SlotBases.Add("ManualSlot_2");

FJsonArray SlotStatuses;
int32 WarningCount = 0;

for (int32 Idx = 0; Idx < SlotBases.Num(); ++Idx)
{
	FString Base = SlotBases[Idx];
	FString PrimaryContent;
	FString BackupContent;
	FString TempContent;

	bool bHasPrimary = FFileHelper::LoadFileToString(PrimaryContent, SaveDir + Base + ".json");
	bool bHasBackup = FFileHelper::LoadFileToString(BackupContent, SaveDir + Base + ".json.bak");
	bool bHasTemp = FFileHelper::LoadFileToString(TempContent, SaveDir + Base + ".json.tmp");

	bool bMissingBackup = bHasPrimary && !bHasBackup;
	if (bMissingBackup || bHasTemp)
	{
		WarningCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("slotBase", Base);
	Entry.SetBoolField("hasPrimary", bHasPrimary);
	Entry.SetBoolField("hasBackup", bHasBackup);
	Entry.SetBoolField("hasOrphanTempFile", bHasTemp);
	Entry.SetBoolField("missingRollbackBackup", bMissingBackup);
	SlotStatuses.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetStringField("saveDir", SaveDir);
Report.SetNumberField("slotsInspected", SlotBases.Num());
Report.SetNumberField("warningCount", WarningCount);
Report.SetBoolField("passed", WarningCount == 0);
Report.SetArrayField("slotStatuses", SlotStatuses);

Log(f"Save atomic backup audit checked {SlotBases.Num()} slots ({WarningCount} backup/temp warnings).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
