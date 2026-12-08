/**
 * @version v1
 * @summary Audits ProjectPackagingSettings DirectoriesToAlwaysCook and DirectoriesToNeverCook for overlapping path prefixes and missing directories.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * check-always-cook-and-never-cook-dir-conflicts
 */
/**
 * @begin check-always-cook-and-never-cook-dir-conflicts
 * @summary Compares DirectoriesToAlwaysCook against DirectoriesToNeverCook in DefaultGame.ini to detect conflicting or non-existent content paths.
 * @topic CodeMode
 */
FString PackagingSection = "/Script/UnrealEd.ProjectPackagingSettings";

TArray<FString> AlwaysCookDirs;
Config::GetArray(PackagingSection, "DirectoriesToAlwaysCook", AlwaysCookDirs, "DefaultGame.ini");

TArray<FString> NeverCookDirs;
Config::GetArray(PackagingSection, "DirectoriesToNeverCook", NeverCookDirs, "DefaultGame.ini");

FJsonArray Conflicts;
FJsonArray MissingDirs;

for (int32 a = 0; a < AlwaysCookDirs.Num(); ++a)
{
	FString AlwaysPath = AlwaysCookDirs[a].Replace("(Path=\"", "").Replace("\")", "").TrimStartAndEnd();
	if (!UEditorAssetSubsystem::Get().DoesDirectoryExist(AlwaysPath))
	{
		MissingDirs.AddString(AlwaysPath);
	}

	for (int32 n = 0; n < NeverCookDirs.Num(); ++n)
	{
		FString NeverPath = NeverCookDirs[n].Replace("(Path=\"", "").Replace("\")", "").TrimStartAndEnd();
		if (AlwaysPath.StartsWith(NeverPath) || NeverPath.StartsWith(AlwaysPath))
		{
			FJsonObject Conflict;
			Conflict.SetStringField("alwaysCookPath", AlwaysPath);
			Conflict.SetStringField("neverCookPath", NeverPath);
			Conflicts.AddObject(Conflict);
		}
	}
}

FJsonObject Report;
Report.SetBoolField("passed", Conflicts.Num() == 0 && MissingDirs.Num() == 0);
Report.SetNumberField("alwaysCookCount", AlwaysCookDirs.Num());
Report.SetNumberField("neverCookCount", NeverCookDirs.Num());
Report.SetNumberField("conflictCount", Conflicts.Num());
Report.SetNumberField("missingDirCount", MissingDirs.Num());
Report.SetArrayField("conflicts", Conflicts);
Report.SetArrayField("missingAlwaysCookDirs", MissingDirs);

UE_LOGFMT(LogAngelscript, Log, "Audited AlwaysCook ({}) vs NeverCook ({}) rules: {} conflicts, {} missing.", AlwaysCookDirs.Num(), NeverCookDirs.Num(), Conflicts.Num(), MissingDirs.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
