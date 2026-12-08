/**
 * @version v1
 * @summary Validates modified UDataTable assets in the active changelist for missing row structs, invalid row keys, and broken soft asset paths.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:FPropertyBridge
 * @topic Cap:ClangAutoBind
 *
 * gate-cl-data-table-row-schema-integrity
 */
/**
 * @begin gate-cl-data-table-row-schema-integrity
 * @summary Loads DataTables modified in the active changelist and inspects their row struct, row key naming, and serialized soft object references.
 * @topic CodeMode
 */
TArray<FString> ChangelistFiles;
SourceControl::GetActiveChangelistFiles(ChangelistFiles);

int32 AuditedTables = 0;
int32 TotalRowsChecked = 0;
FJsonArray Violations;

for (int32 FileIdx = 0; FileIdx < ChangelistFiles.Num(); ++FileIdx)
{
	FString PackageName;
	if (!FPackageName::TryConvertFilenameToLongPackageName(ChangelistFiles[FileIdx], PackageName))
	{
		continue;
	}

	TArray<FAssetData> Assets;
	IAssetRegistry::GetAssetsByPackageName(FName(PackageName), Assets);
	for (int32 AssetIdx = 0; AssetIdx < Assets.Num(); ++AssetIdx)
	{
		if (FString::Format("{}", Assets[AssetIdx].AssetClassPath.AssetName) != "DataTable")
		{
			continue;
		}

		UDataTable Table = Cast<UDataTable>(Assets[AssetIdx].GetAsset());
		if (Table == nullptr)
		{
			continue;
		}

		AuditedTables += 1;
		UScriptStruct RowStruct = Table.GetRowStruct();
		if (RowStruct == nullptr)
		{
			FJsonObject MissingStruct;
			MissingStruct.SetStringField("packageName", PackageName);
			MissingStruct.SetStringField("issue", "NullRowStruct");
			Violations.AddObject(MissingStruct);
			continue;
		}

		TArray<FName> RowNames = Table.GetRowNames();
		TotalRowsChecked += RowNames.Num();

		FJsonArray BadKeys;
		for (int32 RowIdx = 0; RowIdx < RowNames.Num(); ++RowIdx)
		{
			FString KeyStr = FString::Format("{}", RowNames[RowIdx]);
			if (KeyStr.Contains(" ") || KeyStr.StartsWith("NewRow"))
			{
				BadKeys.AddString(KeyStr);
			}
		}

		TArray<FString> MissingSoftPaths;
		Reflection::FindBrokenSoftObjectPathsInAsset(Table, MissingSoftPaths);

		if (BadKeys.Num() > 0 || MissingSoftPaths.Num() > 0)
		{
			FJsonArray BrokenSoftJson;
			for (int32 PathIdx = 0; PathIdx < MissingSoftPaths.Num(); ++PathIdx)
			{
				BrokenSoftJson.AddString(MissingSoftPaths[PathIdx]);
			}

			FJsonObject Issue;
			Issue.SetStringField("packageName", PackageName);
			Issue.SetStringField("rowStruct", RowStruct.GetName());
			Issue.SetNumberField("rowCount", RowNames.Num());
			Issue.SetArrayField("invalidRowKeys", BadKeys);
			Issue.SetArrayField("brokenSoftPaths", BrokenSoftJson);
			Violations.AddObject(Issue);
		}
	}
}

bool bGatePassed = Violations.Num() == 0;
FJsonObject Report;
Report.SetBoolField("gatePassed", bGatePassed);
Report.SetNumberField("auditedDataTables", AuditedTables);
Report.SetNumberField("totalRowsChecked", TotalRowsChecked);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

if (!bGatePassed)
{
	UE_LOGFMT(LogAngelscript, Warning, "DataTable changelist gate failed on {} of {} modified tables.", Violations.Num(), AuditedTables);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "DataTable changelist gate passed ({} tables, {} rows verified).", AuditedTables, TotalRowsChecked);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
