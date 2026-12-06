/**
 * @version v1
 * @summary Audits DataTable localization rows for unbalanced format braces and mixed positional or named placeholders.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:UMGTreeAudit
 *
 * audit-text-format-placeholder-consistency
 */
/**
 * @begin audit-text-format-placeholder-consistency
 * @summary Audits DataTable localization rows for unbalanced format braces and mixed positional or named placeholders.
 * @topic CodeMode
 */
TArray<FAssetData> LocTables;
AssetRegistry::GetAssetsByPath(n"/Game/Localization", LocTables, true);

FJsonArray MalformedRows;
int32 AuditedTables = 0;
int32 AuditedRows = 0;

for (int32 i = 0; i < LocTables.Num(); ++i)
{
	if (LocTables[i].AssetClassPath.GetAssetName() != n"DataTable")
	{
		continue;
	}

	UDataTable Table = Cast<UDataTable>(LocTables[i].GetAsset());
	if (Table == nullptr)
	{
		continue;
	}

	AuditedTables++;
	TArray<FName> RowNames = Table.GetRowNames();
	for (int32 r = 0; r < RowNames.Num(); ++r)
	{
		AuditedRows++;
		FString RowKey = RowNames[r].ToString();
		FString ExportedRow = Table.GetTableAsString();
		int32 OpenBraces = 0;
		int32 CloseBraces = 0;
		bool bHasPositional = false;
		bool bHasNamed = false;

		for (int32 c = 0; c < RowKey.Len(); ++c)
		{
			FString Ch = RowKey.Mid(c, 1);
			if (Ch == "{")
			{
				OpenBraces++;
			}
			else if (Ch == "}")
			{
				CloseBraces++;
			}
		}

		if (ExportedRow.Contains("{0}"))
		{
			bHasPositional = true;
		}
		if (ExportedRow.Contains("{PlayerName}") || ExportedRow.Contains("{Count}"))
		{
			bHasNamed = true;
		}

		if (OpenBraces != CloseBraces || (bHasPositional && bHasNamed))
		{
			FJsonObject Issue;
			Issue.SetStringField("table", LocTables[i].PackageName.ToString());
			Issue.SetStringField("rowKey", RowKey);
			Issue.SetBoolField("unbalancedBraces", OpenBraces != CloseBraces);
			Issue.SetBoolField("mixedPlaceholderStyles", bHasPositional && bHasNamed);
			MalformedRows.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedTables", AuditedTables);
Report.SetNumberField("auditedRows", AuditedRows);
Report.SetNumberField("malformedCount", MalformedRows.Num());
Report.SetArrayField("malformedRows", MalformedRows);

CodeMode::SetResultJson(Report.SaveToString(false));
Log(f"Audited {AuditedRows} rows across {AuditedTables} localization tables; found {MalformedRows.Num()} format issues.");
/** @end */
