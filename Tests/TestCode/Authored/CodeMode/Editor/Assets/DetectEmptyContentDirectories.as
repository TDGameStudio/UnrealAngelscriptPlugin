/**
 * @version v1
 * @summary Check curated content directory roots using UEditorAssetSubsystem and IAssetRegistry::HasAssets to identify empty folders ready for pruning.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * detect-empty-content-directories
 */
/**
 * @begin detect-empty-content-directories
 * @summary Inspect standard /Game content subfolders and report existing directories that recursively contain zero assets.
 * @topic CodeMode
 */
TArray<FString> CandidateFolders;
CandidateFolders.Add("/Game/Art");
CandidateFolders.Add("/Game/Audio");
CandidateFolders.Add("/Game/Blueprints");
CandidateFolders.Add("/Game/Characters");
CandidateFolders.Add("/Game/Cinematics");
CandidateFolders.Add("/Game/Data");
CandidateFolders.Add("/Game/Environment");
CandidateFolders.Add("/Game/Legacy");
CandidateFolders.Add("/Game/Maps");
CandidateFolders.Add("/Game/Materials");
CandidateFolders.Add("/Game/UI");
CandidateFolders.Add("/Game/VFX");

FJsonArray EmptyFolders;
FJsonArray MissingFolders;
FJsonArray PopulatedFolders;

for (int32 Index = 0; Index < CandidateFolders.Num(); ++Index)
{
	FString Folder = CandidateFolders[Index];
	FString RelSubpath = Folder.RightChop(6);
	FString DiskDir = f"{FPaths::ProjectContentDir()}{RelSubpath}";
	if (!FPaths::DirectoryExists(DiskDir))
	{
		MissingFolders.AddString(Folder);
		continue;
	}

	bool bHasAnyAssets = IAssetRegistry::HasAssets(FName(Folder), true);
	if (!bHasAnyAssets)
	{
		EmptyFolders.AddString(Folder);
		Warning(f"Empty content directory detected: {Folder}");
	}
	else
	{
		PopulatedFolders.AddString(Folder);
	}
}

FJsonObject Report;
Report.SetNumberField("checkedFolders", CandidateFolders.Num());
Report.SetNumberField("emptyFolderCount", EmptyFolders.Num());
Report.SetArrayField("emptyFolders", EmptyFolders);
Report.SetArrayField("populatedFolders", PopulatedFolders);
Report.SetArrayField("missingFolders", MissingFolders);

Log(f"Directory hygiene check: {PopulatedFolders.Num()} populated, {EmptyFolders.Num()} empty, {MissingFolders.Num()} absent.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
