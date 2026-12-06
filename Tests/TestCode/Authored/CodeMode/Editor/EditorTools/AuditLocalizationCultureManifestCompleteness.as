/**
 * @version v1
 * @summary Audits Content/Localization/Game culture packs to verify manifest, archive, and PO files exist and are non-empty for every target locale.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:EditorWorkflow
 *
 * audit-localization-culture-manifest-completeness
 */
/**
 * @begin audit-localization-culture-manifest-completeness
 * @summary Inspects Game.manifest and per-culture Game.archive and Game.po files under Content/Localization/Game for missing or empty culture packs.
 * @topic CodeMode
 */
FString LocRoot = FPaths::ProjectContentDir() + "Localization/Game/";
FString ManifestPath = LocRoot + "Game.manifest";
FString ManifestText;
bool bHasManifest = FFileHelper::LoadFileToString(ManifestText, ManifestPath);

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
	FString PoPath = f"{LocRoot}{Culture}/Game.po";
	FString ArchivePath = f"{LocRoot}{Culture}/Game.archive";

	FString PoText;
	FString ArchiveText;
	bool bHasPo = FFileHelper::LoadFileToString(PoText, PoPath) && !PoText.IsEmpty();
	bool bHasArchive = FFileHelper::LoadFileToString(ArchiveText, ArchivePath) && !ArchiveText.IsEmpty();

	if (!bHasPo || !bHasArchive)
	{
		IncompleteCount += 1;
	}

	FJsonObject Item;
	Item.SetStringField("culture", Culture);
	Item.SetBoolField("hasPo", bHasPo);
	Item.SetBoolField("hasArchive", bHasArchive);
	Item.SetNumberField("poBytes", PoText.Len());
	CultureStatuses.AddObject(Item);
}

FJsonObject Report;
Report.SetBoolField("manifestPresent", bHasManifest);
Report.SetBoolField("passed", bHasManifest && IncompleteCount == 0);
Report.SetNumberField("targetCultureCount", TargetCultures.Num());
Report.SetNumberField("incompleteCultureCount", IncompleteCount);
Report.SetArrayField("cultures", CultureStatuses);

Log(f"Audited {TargetCultures.Num()} localization culture packs: {IncompleteCount} incomplete.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
