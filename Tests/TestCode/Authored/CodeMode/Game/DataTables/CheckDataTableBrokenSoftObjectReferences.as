/**
 * @version v1
 * @summary Audits every soft object and soft class reference inside UDataTable rows without loading target assets via Clang C++ FProperty reflection.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:DataTables
 * @topic Cap:FPropertyBridge
 *
 * check-data-table-broken-soft-object-references
 */
/**
 * @begin check-data-table-broken-soft-object-references
 * @summary Walks UDataTable::GetRowMap() using FSoftObjectProperty and FSoftClassProperty reflection to detect broken soft references against AssetRegistry.
 * @topic CodeMode
 */
TArray<FAssetData> TableAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(n"/Script/Engine", n"DataTable"), TableAssets);

FJsonArray BrokenRefs;
int32 ScannedTables = 0;
int32 ScannedSoftCells = 0;

for (int32 i = 0; i < TableAssets.Num(); ++i)
{
	UDataTable Table = Cast<UDataTable>(TableAssets[i].GetAsset());
	if (Table == nullptr || Table.GetRowStruct() == nullptr)
	{
		continue;
	}

	ScannedTables++;
	FString TablePath = Table.GetPathName();
	UScriptStruct RowStruct = Table.GetRowStruct();
	TMap<FName, FDataTableRowView> RowMap = Table.GetRowMap();

	for (auto RowName, auto RowView : RowMap)
	{
		if (!RowView.IsValid())
		{
			continue;
		}

		TArray<FSoftObjectPath> ExtractedPaths;
		TArray<FString> ExtractedFields;
		Reflection::ExtractSoftObjectPathsFromStruct(RowStruct, RowView, ExtractedPaths, ExtractedFields);

		for (int32 p = 0; p < ExtractedPaths.Num(); ++p)
		{
			FSoftObjectPath SoftPath = ExtractedPaths[p];
			if (!SoftPath.IsValid())
			{
				continue;
			}

			ScannedSoftCells++;
			FAssetData TargetAsset = IAssetRegistry::GetAssetByObjectPath(SoftPath);
			if (!TargetAsset.IsValid())
			{
				FJsonObject Broken;
				Broken.SetStringField("table", TablePath);
				Broken.SetStringField("rowName", RowName.ToString());
				Broken.SetStringField("field", ExtractedFields[p]);
				Broken.SetStringField("brokenSoftPath", SoftPath.ToString());
				BrokenRefs.AddObject(Broken);
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedTables", ScannedTables);
Report.SetNumberField("scannedSoftCells", ScannedSoftCells);
Report.SetNumberField("brokenSoftRefCount", BrokenRefs.Num());
Report.SetArrayField("brokenReferences", BrokenRefs);

if (BrokenRefs.Num() > 0)
{
	Warning(f"Found {BrokenRefs.Num()} broken soft references across {ScannedSoftCells} DataTable cells in {ScannedTables} tables.");
}
else
{
	Log(f"Verified {ScannedSoftCells} soft references across {ScannedTables} DataTables with zero broken paths.");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
