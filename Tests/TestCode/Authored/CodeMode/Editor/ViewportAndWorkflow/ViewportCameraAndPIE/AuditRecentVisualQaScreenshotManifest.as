/**
 * @version v1
 * @summary Audits a saved Visual QA screenshot manifest on disk against the active level name and required camera angle tokens.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:EditorWorkflow
 *
 * audit-recent-visual-qa-screenshot-manifest
 */
/**
 * @begin audit-recent-visual-qa-screenshot-manifest
 * @summary Reads the baseline manifest file under Saved/VisualQA via FFileHelper and verifies required angle coverage for the current world.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available to audit Visual QA manifest.");
}

FString LevelName = World.GetName();
FString ManifestPath = FPaths::ProjectSavedDir() + "VisualQA/Baselines/" + LevelName + "/baseline_manifest.json";
FString RawManifest;
bool bManifestExists = FFileHelper::LoadFileToString(RawManifest, ManifestPath);

TArray<FString> RequiredTokens;
RequiredTokens.Add("Bookmark_0.png");
RequiredTokens.Add("Bookmark_1.png");
RequiredTokens.Add(LevelName);

FJsonArray MissingTokens;
if (bManifestExists)
{
	for (int32 Index = 0; Index < RequiredTokens.Num(); ++Index)
	{
		if (!RawManifest.Contains(RequiredTokens[Index]))
		{
			MissingTokens.AddString(RequiredTokens[Index]);
		}
	}
}
else
{
	MissingTokens.AddString("baseline_manifest.json");
}

FJsonObject Report;
Report.SetStringField("level", LevelName);
Report.SetStringField("manifestPath", ManifestPath);
Report.SetBoolField("manifestFound", bManifestExists);
Report.SetNumberField("manifestBytes", RawManifest.Len());
Report.SetNumberField("missingRequiredCount", MissingTokens.Num());
Report.SetArrayField("missingRequired", MissingTokens);

if (!bManifestExists || MissingTokens.Num() > 0)
{
	Warning(f"Visual QA manifest audit for {LevelName} found {MissingTokens.Num()} missing requirement(s).");
}
else
{
	Log(f"Visual QA manifest for {LevelName} verified ({RawManifest.Len()} bytes).");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
