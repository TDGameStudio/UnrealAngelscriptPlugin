/**
 * @version v1
 * @summary Audits UDataTable rows via FProperty reflection to detect broken or unresolvable TSoftObjectPtr and TSoftClassPtr references.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:FPropertyBridge
 *
 * check-data-table-null-soft-references
 */
/**
 * @begin check-data-table-null-soft-references
 * @summary Walks every FSoftObjectProperty and FSoftClassProperty across UDataTable rows and validates target paths against the AssetRegistry.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(n"/Game/Data", Assets, true);

FJsonArray BrokenRefs;
int32 ScannedTables = 0;
int32 ScannedRows = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != n"DataTable")
	{
		continue;
	}

	UDataTable Table = Cast<UDataTable>(Asset.GetAsset());
	if (Table == nullptr || Table.GetRowStruct() == nullptr)
	{
		continue;
	}

	ScannedTables += 1;
	TArray<FName> RowNames = Table.GetRowNames();
	for (int32 RIdx = 0; RIdx < RowNames.Num(); ++RIdx)
	{
		ScannedRows += 1;
		TArray<FSoftReferenceFieldInfo> SoftFields;
		Reflection::ExtractDataTableRowSoftReferences(Table, RowNames[RIdx], SoftFields);

		for (int32 FIdx = 0; FIdx < SoftFields.Num(); ++FIdx)
		{
			FSoftReferenceFieldInfo RefInfo = SoftFields[FIdx];
			if (RefInfo.AssetPath.IsEmpty())
			{
				continue;
			}

			FAssetData TargetAsset = IAssetRegistry::GetAssetByObjectPath(RefInfo.AssetPath);
			if (!TargetAsset.IsValid())
			{
				FJsonObject Entry;
				Entry.SetStringField("tablePath", Table.GetPathName());
				Entry.SetStringField("rowName", RowNames[RIdx].ToString());
				Entry.SetStringField("propertyName", RefInfo.PropertyName);
				Entry.SetStringField("brokenAssetPath", RefInfo.AssetPath);
				BrokenRefs.AddObject(Entry);
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedTables", ScannedTables);
Report.SetNumberField("scannedRows", ScannedRows);
Report.SetNumberField("brokenSoftReferenceCount", BrokenRefs.Num());
Report.SetArrayField("brokenReferences", BrokenRefs);

if (BrokenRefs.Num() > 0)
{
	Warning(f"Detected {BrokenRefs.Num()} broken soft object/class references across {ScannedRows} rows in {ScannedTables} DataTables.");
}
else
{
	Log(f"All soft references across {ScannedRows} rows in {ScannedTables} DataTables resolved cleanly.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
