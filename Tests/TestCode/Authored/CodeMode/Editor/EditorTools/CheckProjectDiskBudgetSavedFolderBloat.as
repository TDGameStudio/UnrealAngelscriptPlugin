/**
 * @version v1
 * @summary Inspects project content and saved directory paths via FPaths and writes a structured workspace hygiene manifest for automation pipelines.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 *
 * check-project-disk-budget-saved-folder-bloat
 */
/**
 * @begin check-project-disk-budget-saved-folder-bloat
 * @summary Resolves key project directories via FPaths, counts /Game/ packages via AssetRegistry, and saves a hygiene summary under Saved/AgentTemp.
 * @topic CodeMode
 */
FString ContentDir = FPaths::ProjectContentDir();
FString SavedDir = FPaths::ProjectSavedDir();
FString ConfigDir = FPaths::ProjectConfigDir();

TArray<FAssetData> AllGameAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), AllGameAssets, true);

int32 MapCount = 0;
int32 TextureCount = 0;
int32 BlueprintCount = 0;

for (int32 Index = 0; Index < AllGameAssets.Num(); ++Index)
{
	FString ClassName = AllGameAssets[Index].AssetClassPath.ToString();
	if (ClassName.EndsWith(".World"))
	{
		MapCount += 1;
	}
	else if (ClassName.EndsWith(".Texture2D"))
	{
		TextureCount += 1;
	}
	else if (ClassName.EndsWith(".Blueprint") || ClassName.EndsWith(".WidgetBlueprint"))
	{
		BlueprintCount += 1;
	}
}

FString ManifestPath = SavedDir + "AgentTemp/workspace_hygiene_manifest.json";

FJsonObject Report;
Report.SetStringField("contentDir", ContentDir);
Report.SetStringField("savedDir", SavedDir);
Report.SetStringField("configDir", ConfigDir);
Report.SetNumberField("totalGameAssets", AllGameAssets.Num());
Report.SetNumberField("mapCount", MapCount);
Report.SetNumberField("texture2DCount", TextureCount);
Report.SetNumberField("blueprintCount", BlueprintCount);
Report.SetStringField("manifestPath", ManifestPath);

FString Payload = Report.SaveToString(false);
bool bWroteManifest = CodeMode::WriteArtifact("workspace_hygiene_manifest.json", Payload);
if (!bWroteManifest)
{
	UE_LOGFMT(LogAngelscript, Warning, "Unable to write hygiene manifest to {}.", ManifestPath);
}

UE_LOGFMT(LogAngelscript, Log, "Workspace hygiene audit: {} /Game/ assets ({} maps, {} textures, {} blueprints).", AllGameAssets.Num(), MapCount, TextureCount, BlueprintCount);
CodeMode::SetResultJson(Payload);
/** @end */
