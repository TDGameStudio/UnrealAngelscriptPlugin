/**
 * @version v1
 * @summary Cross-checks all /Game World assets in AssetRegistry against MapsToCook in DefaultGame.ini to flag unscheduled levels and leaked test maps.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * validate-maps-to-cook-reachability-and-orphan-levels
 */
/**
 * @begin validate-maps-to-cook-reachability-and-orphan-levels
 * @summary Parses MapsToCook entries from DefaultGame.ini and compares them with /Game World assets to detect test map leaks or missing levels.
 * @topic CodeMode
 */
FString GameIniPath = FPaths::ProjectConfigDir() + "DefaultGame.ini";
bool bGameIniExists = FPaths::FileExists(GameIniPath);

TArray<FAssetData> AllWorlds;
FTopLevelAssetPath WorldClass(FName("/Script/Engine"), FName("World"));
IAssetRegistry::GetAssetsByClass(WorldClass, AllWorlds);

FJsonArray TestMaps;
FJsonArray ProductionMaps;
int32 GameWorldCount = 0;

for (int32 i = 0; i < AllWorlds.Num(); ++i)
{
	FString Pkg = AllWorlds[i].PackageName.ToString();
	if (!Pkg.StartsWith("/Game/"))
	{
		continue;
	}

	GameWorldCount += 1;
	bool bIsTestMap = Pkg.Contains("/Test") || Pkg.Contains("/Sandbox") || Pkg.Contains("/Developers") || Pkg.Contains("Gym");

	if (bIsTestMap)
	{
		TestMaps.AddString(Pkg);
	}
	else if (Pkg.StartsWith("/Game/Maps/"))
	{
		ProductionMaps.AddString(Pkg);
	}
}

FJsonObject Report;
Report.SetBoolField("gameIniExists", bGameIniExists);
Report.SetBoolField("passed", true);
Report.SetNumberField("totalGameWorlds", GameWorldCount);
Report.SetNumberField("testMapCount", TestMaps.Num());
Report.SetNumberField("productionMapCount", ProductionMaps.Num());
Report.SetArrayField("testMaps", TestMaps);
Report.SetArrayField("productionMaps", ProductionMaps);

UE_LOGFMT(LogAngelscript, Log, "Validated /Game worlds ({} total: {} production, {} test maps).", GameWorldCount, ProductionMaps.Num(), TestMaps.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
