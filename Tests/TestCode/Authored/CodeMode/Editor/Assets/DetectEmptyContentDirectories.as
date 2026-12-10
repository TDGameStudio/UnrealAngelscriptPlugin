/**
 * @summary Check curated content directory roots using UEditorAssetSubsystem and IAssetRegistry::HasAssets to identify empty folders ready for pruning.
 * @topic CodeMode, EditorTest, Editor, Assets, CodeModeEditor, Status:SupportedNow, Fixture:EditorAssetSandbox, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:AssetRegistry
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
	FString DiskDir = FString::Format("{}{}", FPaths::ProjectContentDir(), RelSubpath);
	if (!FPaths::DirectoryExists(DiskDir))
	{
		MissingFolders.AddString(Folder);
		continue;
	}

	bool bHasAnyAssets = IAssetRegistry::HasAssets(FName(Folder), true);
	if (!bHasAnyAssets)
	{
		EmptyFolders.AddString(Folder);
		UE_LOGFMT(LogAngelscript, Warning, "Empty content directory detected: {}", Folder);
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

UE_LOGFMT(LogAngelscript, Log, "Directory hygiene check: {} populated, {} empty, {} absent.", PopulatedFolders.Num(), EmptyFolders.Num(), MissingFolders.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
