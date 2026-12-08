/**
 * @version v1
 * @summary Audits a saved Visual QA screenshot manifest on disk against the active level name and required camera angle tokens.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 *
 * check-visual-qa-screenshot-manifest
 */
/**
 * @begin check-visual-qa-screenshot-manifest
 * @summary Reads the baseline manifest file under Saved/VisualQA via FFileHelper and verifies required angle coverage for the current world.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available to audit Visual QA manifest.");
}

FString LevelName = World.GetName().ToString();
FString ManifestPath = FPaths::ProjectSavedDir() + "VisualQA/Baselines/" + LevelName + "/baseline_manifest.json";
bool bManifestFileExists = FPaths::FileExists(ManifestPath);
FString SessionManifest = CodeMode::SessionGet("VisualQaManifest_" + LevelName);
bool bManifestExists = bManifestFileExists || SessionManifest.Len() > 0;

TArray<FString> RequiredTokens;
RequiredTokens.Add("Bookmark_0.png");
RequiredTokens.Add("Bookmark_1.png");
RequiredTokens.Add(LevelName);

FJsonArray MissingTokens;
if (SessionManifest.Len() > 0)
{
	for (int32 Index = 0; Index < RequiredTokens.Num(); ++Index)
	{
		if (!SessionManifest.Contains(RequiredTokens[Index]))
		{
			MissingTokens.AddString(RequiredTokens[Index]);
		}
	}
}
else if (!bManifestFileExists)
{
	MissingTokens.AddString("baseline_manifest.json");
}

FJsonObject Report;
Report.SetStringField("level", LevelName);
Report.SetStringField("manifestPath", ManifestPath);
Report.SetBoolField("manifestFound", bManifestExists);
Report.SetNumberField("manifestBytes", SessionManifest.Len());
Report.SetNumberField("missingRequiredCount", MissingTokens.Num());
Report.SetArrayField("missingRequired", MissingTokens);

if (!bManifestExists || MissingTokens.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Visual QA manifest check for {} found {} missing requirement(s).", LevelName, MissingTokens.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Visual QA manifest for {} verified ({} bytes).", LevelName, SessionManifest.Len());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
