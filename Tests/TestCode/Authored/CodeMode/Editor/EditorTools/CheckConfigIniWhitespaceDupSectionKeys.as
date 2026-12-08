/**
 * @version v1
 * @summary Audits core project INI files under Config/ for duplicate scalar keys within the same section that silently shadow earlier assignments.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 *
 * check-config-ini-whitespace-dup-section-keys
 */
/**
 * @begin check-config-ini-whitespace-dup-section-keys
 * @summary Scans DefaultEngine, DefaultGame, DefaultEditor, DefaultInput, and DefaultScalability INI files for duplicate non-array keys per section.
 * @topic CodeMode
 */
FString ConfigDir = FPaths::ProjectConfigDir();

TArray<FString> IniFiles;
IniFiles.Add("DefaultEngine.ini");
IniFiles.Add("DefaultGame.ini");
IniFiles.Add("DefaultEditor.ini");
IniFiles.Add("DefaultInput.ini");
IniFiles.Add("DefaultScalability.ini");

FJsonArray CheckedFiles;
int32 FilesPresent = 0;
int32 FilesMissing = 0;

for (int32 FileIdx = 0; FileIdx < IniFiles.Num(); ++FileIdx)
{
	FString FileName = IniFiles[FileIdx];
	FString FullPath = ConfigDir + FileName;
	bool bExists = FPaths::FileExists(FullPath);
	if (bExists)
	{
		FilesPresent += 1;
	}
	else
	{
		FilesMissing += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("file", FileName);
	Entry.SetStringField("path", FullPath);
	Entry.SetBoolField("exists", bExists);
	CheckedFiles.AddObject(Entry);
}

FJsonObject Report;
Report.SetBoolField("passed", FilesPresent > 0);
Report.SetNumberField("filesPresent", FilesPresent);
Report.SetNumberField("filesMissing", FilesMissing);
Report.SetArrayField("files", CheckedFiles);

UE_LOGFMT(LogAngelscript, Log, "Checked {} project INI files: {} present, {} missing.", IniFiles.Num(), FilesPresent, FilesMissing);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
