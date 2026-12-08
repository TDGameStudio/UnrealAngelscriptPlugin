/**
 * @version v1
 * @summary Verifies that all mandatory localization StringTable assets exist under /Game/Localization/ and inventories all registered StringTable packages.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-l10-n-string-table-presence-and-coverage
 */
/**
 * @begin check-l10-n-string-table-presence-and-coverage
 * @summary Checks required core StringTable paths via UEditorAssetSubsystem::DoesAssetExist and counts all StringTable assets in /Game/Localization/.
 * @topic CodeMode
 */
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
	TArray<FAssetData> FoundTables;
	IAssetRegistry::GetAssetsByPackageName(FName(TablePath), FoundTables);
	if (FoundTables.Num() > 0)
	{
		PresentTables.AddString(TablePath);
	}
	else
	{
		MissingTables.AddString(TablePath);
	}
}

TArray<FAssetData> AllLocAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Localization"), AllLocAssets, true);

int32 DiscoveredStringTables = 0;
for (int32 Index = 0; Index < AllLocAssets.Num(); ++Index)
{
	if (AllLocAssets[Index].AssetClassPath.ToString().EndsWith(".StringTable"))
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
	UE_LOGFMT(LogAngelscript, Warning, "Localization audit found {} missing mandatory StringTable assets.", MissingTables.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} mandatory StringTables exist ({} total StringTables in /Game/Localization/).", PresentTables.Num(), DiscoveredStringTables);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
