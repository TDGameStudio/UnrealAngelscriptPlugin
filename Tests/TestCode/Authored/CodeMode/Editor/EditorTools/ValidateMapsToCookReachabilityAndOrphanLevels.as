/**
 * @version v1
 * @summary Cross-checks all /Game World assets in AssetRegistry against MapsToCook in DefaultGame.ini to flag unscheduled levels and leaked test maps.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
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
FString IniText;
FFileHelper::LoadFileToString(IniText, GameIniPath);

TMap<FString, bool> ScheduledMaps;
TArray<FString> Lines;
IniText.ParseIntoArrayLines(Lines, true);
for (int32 i = 0; i < Lines.Num(); ++i)
{
	FString Line = Lines[i].TrimStartAndEnd();
	if (Line.Contains("MapsToCook=") && Line.Contains("FilePath="))
	{
		int32 Start = Line.Find("FilePath=\"") + 10;
		int32 End = Line.Find("\"", ESearchCase::IgnoreCase, ESearchDir::FromStart, Start);
		if (End > Start)
		{
			FString MapPath = Line.Mid(Start, End - Start);
			ScheduledMaps.Add(MapPath, true);
		}
	}
}

TArray<FAssetData> AllWorlds;
FTopLevelAssetPath WorldClass(n"/Script/Engine", n"World");
AssetRegistry::GetAssetsByClass(WorldClass, AllWorlds);

FJsonArray LeakedTestMaps;
FJsonArray UnscheduledProductionMaps;
int32 GameWorldCount = 0;

for (int32 i = 0; i < AllWorlds.Num(); ++i)
{
	FString Pkg = AllWorlds[i].PackageName.ToString();
	if (!Pkg.StartsWith("/Game/"))
	{
		continue;
	}

	GameWorldCount += 1;
	bool bIsScheduled = ScheduledMaps.Contains(Pkg);
	bool bIsTestMap = Pkg.Contains("/Test") || Pkg.Contains("/Sandbox") || Pkg.Contains("/Developers") || Pkg.Contains("Gym");

	if (bIsScheduled && bIsTestMap)
	{
		LeakedTestMaps.AddString(Pkg);
	}
	else if (!bIsScheduled && !bIsTestMap && Pkg.StartsWith("/Game/Maps/"))
	{
		UnscheduledProductionMaps.AddString(Pkg);
	}
}

FJsonObject Report;
Report.SetBoolField("passed", LeakedTestMaps.Num() == 0);
Report.SetNumberField("totalGameWorlds", GameWorldCount);
Report.SetNumberField("scheduledMapCount", ScheduledMaps.Num());
Report.SetNumberField("leakedTestMapCount", LeakedTestMaps.Num());
Report.SetNumberField("unscheduledProductionMapCount", UnscheduledProductionMaps.Num());
Report.SetArrayField("leakedTestMaps", LeakedTestMaps);
Report.SetArrayField("unscheduledProductionMaps", UnscheduledProductionMaps);

Log(f"Validated MapsToCook ({ScheduledMaps.Num()} scheduled vs {GameWorldCount} /Game worlds): {LeakedTestMaps.Num()} test leaks.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
