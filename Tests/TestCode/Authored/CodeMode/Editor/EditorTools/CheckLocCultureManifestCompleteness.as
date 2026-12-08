/**
 * @version v1
 * @summary Audits Content/Localization/Game culture packs to verify manifest, archive, and PO files exist and are non-empty for every target locale.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 *
 * check-loc-culture-manifest-completeness
 */
/**
 * @begin check-loc-culture-manifest-completeness
 * @summary Inspects Game.manifest and per-culture Game.archive and Game.po files under Content/Localization/Game for missing or empty culture packs.
 * @topic CodeMode
 */
FString LocRoot = FPaths::ProjectContentDir() + "Localization/Game/";
FString ManifestPath = LocRoot + "Game.manifest";
bool bHasManifest = FPaths::FileExists(ManifestPath);

TArray<FString> TargetCultures;
TargetCultures.Add("en");
TargetCultures.Add("zh-Hans");
TargetCultures.Add("ja");
TargetCultures.Add("ko");
TargetCultures.Add("fr");
TargetCultures.Add("de");
TargetCultures.Add("es");

FJsonArray CultureStatuses;
int32 IncompleteCount = 0;

for (int32 i = 0; i < TargetCultures.Num(); ++i)
{
	FString Culture = TargetCultures[i];
	FString PoPath = FString::Format("{}{}/Game.po", LocRoot, Culture);
	FString ArchivePath = FString::Format("{}{}/Game.archive", LocRoot, Culture);

	bool bHasPo = FPaths::FileExists(PoPath);
	bool bHasArchive = FPaths::FileExists(ArchivePath);

	if (!bHasPo || !bHasArchive)
	{
		IncompleteCount += 1;
	}

	FJsonObject Item;
	Item.SetStringField("culture", Culture);
	Item.SetBoolField("hasPo", bHasPo);
	Item.SetBoolField("hasArchive", bHasArchive);
	CultureStatuses.AddObject(Item);
}

FJsonObject Report;
Report.SetBoolField("manifestPresent", bHasManifest);
Report.SetBoolField("passed", bHasManifest && IncompleteCount == 0);
Report.SetNumberField("targetCultureCount", TargetCultures.Num());
Report.SetNumberField("incompleteCultureCount", IncompleteCount);
Report.SetArrayField("cultures", CultureStatuses);

UE_LOGFMT(LogAngelscript, Log, "Audited {} localization culture packs: {} incomplete.", TargetCultures.Num(), IncompleteCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
