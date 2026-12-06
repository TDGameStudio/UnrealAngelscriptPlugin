/**
 * @version v1
 * @summary Audits core project INI files under Config/ for duplicate scalar keys within the same section that silently shadow earlier assignments.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:EditorWorkflow
 *
 * audit-config-ini-whitespace-and-duplicate-section-keys
 */
/**
 * @begin audit-config-ini-whitespace-and-duplicate-section-keys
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

FJsonArray Duplicates;
int32 FilesScanned = 0;

for (int32 FileIdx = 0; FileIdx < IniFiles.Num(); ++FileIdx)
{
	FString FileName = IniFiles[FileIdx];
	FString Content;
	if (!FFileHelper::LoadFileToString(Content, ConfigDir + FileName))
	{
		continue;
	}

	FilesScanned += 1;
	TArray<FString> Lines;
	Content.ParseIntoArrayLines(Lines, true);

	FString CurrentSection = "";
	TMap<FString, int32> SeenKeysInFile;

	for (int32 LineIdx = 0; LineIdx < Lines.Num(); ++LineIdx)
	{
		FString Line = Lines[LineIdx].TrimStartAndEnd();
		if (Line.IsEmpty() || Line.StartsWith(";") || Line.StartsWith("#"))
		{
			continue;
		}
		if (Line.StartsWith("[") && Line.EndsWith("]"))
		{
			CurrentSection = Line;
			continue;
		}
		if (Line.StartsWith("+") || Line.StartsWith("-") || Line.StartsWith(".") || Line.StartsWith("!"))
		{
			continue;
		}

		int32 EqIdx = Line.Find("=");
		if (EqIdx <= 0)
		{
			continue;
		}

		FString Key = Line.Left(EqIdx).TrimStartAndEnd();
		FString CompositeKey = f"{CurrentSection}|{Key}";
		if (SeenKeysInFile.Contains(CompositeKey))
		{
			int32 FirstLine = SeenKeysInFile[CompositeKey];
			FJsonObject Dup;
			Dup.SetStringField("file", FileName);
			Dup.SetStringField("section", CurrentSection);
			Dup.SetStringField("key", Key);
			Dup.SetNumberField("firstLine", FirstLine);
			Dup.SetNumberField("duplicateLine", LineIdx + 1);
			Duplicates.AddObject(Dup);
		}
		else
		{
			SeenKeysInFile.Add(CompositeKey, LineIdx + 1);
		}
	}
}

FJsonObject Report;
Report.SetBoolField("passed", Duplicates.Num() == 0);
Report.SetNumberField("filesScanned", FilesScanned);
Report.SetNumberField("duplicateKeyCount", Duplicates.Num());
Report.SetArrayField("duplicates", Duplicates);

Log(f"Scanned {FilesScanned} project INI files for duplicate scalar keys: {Duplicates.Num()} duplicates found.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
