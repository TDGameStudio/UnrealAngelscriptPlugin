/**
 * @version v1
 * @summary Audits UCompositeDataTable parent stacks to detect duplicate row keys silently shadowed by higher-priority parent tables.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:DataTableAuthoring
 *
 * check-composite-data-table-shadowed-rows
 */
/**
 * @begin check-composite-data-table-shadowed-rows
 * @summary Walks UCompositeDataTable parent table order and reports every row key overridden across multiple parent tables.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray ShadowFindings;
int32 ScannedCompositeTables = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("CompositeDataTable"))
	{
		continue;
	}

	UCompositeDataTable CompTable = Cast<UCompositeDataTable>(Asset.GetAsset());
	if (CompTable == nullptr)
	{
		continue;
	}

	ScannedCompositeTables += 1;

	TArray<UDataTable> ParentTables;
	DataTableAudit::GetCompositeParentTables(CompTable, ParentTables);

	TMap<FName, FString> RowOwnerTable;
	for (int32 PIdx = 0; PIdx < ParentTables.Num(); ++PIdx)
	{
		UDataTable Parent = ParentTables[PIdx];
		if (Parent == nullptr)
		{
			continue;
		}

		FString ParentName = Parent.GetPathName();
		TArray<FName> ParentRows = Parent.GetRowNames();
		for (int32 RIdx = 0; RIdx < ParentRows.Num(); ++RIdx)
		{
			FName RowKey = ParentRows[RIdx];
			FString PreviousOwner;
			if (RowOwnerTable.Find(RowKey, PreviousOwner))
			{
				FJsonObject Entry;
				Entry.SetStringField("compositeTable", CompTable.GetPathName());
				Entry.SetStringField("rowKey", RowKey.ToString());
				Entry.SetStringField("shadowedParentTable", PreviousOwner);
				Entry.SetStringField("overridingParentTable", ParentName);
				ShadowFindings.AddObject(Entry);
			}
			RowOwnerTable.Add(RowKey, ParentName);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedCompositeTables", ScannedCompositeTables);
Report.SetNumberField("shadowedRowCount", ShadowFindings.Num());
Report.SetArrayField("shadowedRows", ShadowFindings);

if (ShadowFindings.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} shadowed row overrides across {} CompositeDataTables.", ShadowFindings.Num(), ScannedCompositeTables);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "No shadowed parent row collisions found across {} CompositeDataTables.", ScannedCompositeTables);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
