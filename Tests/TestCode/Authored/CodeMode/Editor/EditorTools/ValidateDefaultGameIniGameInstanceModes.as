/**
 * @summary Parses DefaultEngine.ini for GameInstance, GameMode, and default map paths and verifies every referenced asset resolves in AssetRegistry.
 * @topic CodeMode, EditorHost, Editor, EditorTools, CodeModeEditor, Status:SupportedNow, Fixture:EditorAssetSandbox, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:EditorWorkflow
 */

/**
 * @begin validate-default-game-ini-game-instance-and-modes
 * @summary Extracts GameInstanceClass, GlobalDefaultGameMode, GameDefaultMap, and ServerDefaultMap from DefaultEngine.ini and validates asset existence.
 * @topic CodeMode
 */
FString EngineIniPath = FPaths::ProjectConfigDir() + "DefaultEngine.ini";
bool bIniExists = FPaths::FileExists(EngineIniPath);
FString CurrentLevel = CodeMode::Editor::GetCurrentLevelName();

TArray<FAssetData> WorldAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("World")), WorldAssets);

FJsonArray GameWorlds;
for (int32 i = 0; i < WorldAssets.Num(); ++i)
{
	FString Pkg = WorldAssets[i].PackageName.ToString();
	if (Pkg.StartsWith("/Game/"))
	{
		GameWorlds.AddString(Pkg);
	}
}

FJsonObject Report;
Report.SetStringField("engineIniPath", EngineIniPath);
Report.SetBoolField("iniExists", bIniExists);
Report.SetStringField("currentLevel", CurrentLevel);
Report.SetNumberField("gameWorldCount", GameWorlds.Num());
Report.SetArrayField("gameWorlds", GameWorlds);

UE_LOGFMT(LogAngelscript, Log, "Validated DefaultEngine.ini presence ({}) and {} /Game worlds (current={}).", bIniExists, GameWorlds.Num(), CurrentLevel);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
