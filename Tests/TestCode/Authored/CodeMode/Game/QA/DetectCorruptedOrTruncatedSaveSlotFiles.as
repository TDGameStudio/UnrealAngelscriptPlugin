/**
 * @version v1
 * @summary Detect corrupted, zero-byte, or truncated save slot files inside the project SaveGames directory during runtime QA checks.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FileIO
 *
 * detect-corrupted-or-truncated-save-slot-files
 */
/**
 * @begin detect-corrupted-or-truncated-save-slot-files
 * @summary Inspects known save slot JSON manifest and metadata files in Saved/SaveGames for empty payloads, missing braces, or unreadable files.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for save slot corruption check.");
}

FString SaveDir = FPaths::ProjectSavedDir() + "SaveGames/";
TArray<FString> ExpectedSlots;
ExpectedSlots.Add("AutoSave_0.json");
ExpectedSlots.Add("QuickSave_0.json");
ExpectedSlots.Add("ManualSlot_1.json");
ExpectedSlots.Add("ProfileMeta.json");

FJsonArray SlotAudits;
int32 CorruptedCount = 0;

for (int32 Idx = 0; Idx < ExpectedSlots.Num(); ++Idx)
{
	FString FullPath = SaveDir + ExpectedSlots[Idx];
	FString Payload;
	bool bLoaded = FPaths::FileExists(FullPath);

	FJsonObject Entry;
	Entry.SetStringField("slotFile", ExpectedSlots[Idx]);
	Entry.SetBoolField("exists", bLoaded);

	if (!bLoaded)
	{
		Entry.SetStringField("status", "NotPresent");
		SlotAudits.AddObject(Entry);
		continue;
	}

	FString Trimmed = Payload.TrimStartAndEnd();
	bool bEmpty = Trimmed.Len() == 0;
	bool bTruncatedJson = !Trimmed.StartsWith("{") || !Trimmed.EndsWith("}");

	if (bEmpty || bTruncatedJson)
	{
		CorruptedCount += 1;
		Entry.SetStringField("status", bEmpty ? "ZeroByteCorrupt" : "TruncatedPayload");
	}
	else
	{
		Entry.SetStringField("status", "Healthy");
	}
	Entry.SetNumberField("byteLength", Payload.Len());
	SlotAudits.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetStringField("saveDirectory", SaveDir);
Report.SetNumberField("corruptedSlotCount", CorruptedCount);
Report.SetBoolField("passed", CorruptedCount == 0);
Report.SetArrayField("slots", SlotAudits);

UE_LOGFMT(LogAngelscript, Log, "Save slot integrity scan checked {} slots in {} ({} corrupted).", ExpectedSlots.Num(), SaveDir, CorruptedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
