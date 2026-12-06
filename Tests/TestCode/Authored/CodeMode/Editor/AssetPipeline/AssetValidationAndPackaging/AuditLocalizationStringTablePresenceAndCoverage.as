/**
 * @version v1
 * @summary Verifies that all mandatory localization StringTable assets exist under /Game/Localization/ and inventories all registered StringTable packages.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:AssetRegistry
 *
 * audit-localization-string-table-presence-and-coverage
 */
/**
 * @begin audit-localization-string-table-presence-and-coverage
 * @summary Checks required core StringTable paths via UEditorAssetSubsystem::DoesAssetExist and counts all StringTable assets in /Game/Localization/.
 * @topic CodeMode
 */
UEditorAssetSubsystem AssetSubsys = UEditorAssetSubsystem::Get();
if (AssetSubsys == nullptr)
{
	Throw("UEditorAssetSubsystem is unavailable for localization StringTable presence checks.");
}

TArray<FString> RequiredTables;
RequiredTables.Add("/Game/Localization/ST_UI_Common");
RequiredTables.Add("/Game/Localization/ST_Items");
RequiredTables.Add("/Game/Localization/ST_Quests");
RequiredTables.Add("/Game/Localization/ST_Errors");
RequiredTables.Add("/Game/Localization/ST_Settings");

FJsonArray PresentTables;
FJsonArray MissingTables;

for (int32 Index = 0; Index < RequiredTables.Num(); ++Index)
{
	FString TablePath = RequiredTables[Index];
	if (AssetSubsys.DoesAssetExist(TablePath))
	{
		PresentTables.AddString(TablePath);
	}
	else
	{
		MissingTables.AddString(TablePath);
	}
}

TArray<FAssetData> AllLocAssets;
AssetRegistry::GetAssetsByPath(n"/Game/Localization", AllLocAssets, true);

int32 DiscoveredStringTables = 0;
for (int32 Index = 0; Index < AllLocAssets.Num(); ++Index)
{
	if (AllLocAssets[Index].AssetClassPath.AssetName == n"StringTable")
	{
		DiscoveredStringTables += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("requiredTableCount", RequiredTables.Num());
Report.SetNumberField("presentRequiredCount", PresentTables.Num());
Report.SetNumberField("missingRequiredCount", MissingTables.Num());
Report.SetNumberField("totalDiscoveredStringTables", DiscoveredStringTables);
Report.SetArrayField("presentTables", PresentTables);
Report.SetArrayField("missingTables", MissingTables);

if (MissingTables.Num() > 0)
{
	Warning(f"Localization audit found {MissingTables.Num()} missing mandatory StringTable assets.");
}
else
{
	Log(f"All {PresentTables.Num()} mandatory StringTables exist ({DiscoveredStringTables} total StringTables in /Game/Localization/).");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
