/**
 * @version v1
 * @summary Queries LoadErrors and AssetCheck FMessageLog channels to aggregate missing package imports and data validation failures.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * dump-load-errors-and-asset-check-message-logs
 */
/**
 * @begin dump-load-errors-and-asset-check-message-logs
 * @summary Inspects LoadErrors and AssetCheck message logs to collect broken references and validation errors into a combined report.
 * @topic CodeMode
 */
TArray<FMessageLogEntryInfo> LoadErrors;
EditorMessageLog::GetMessages(FName("LoadErrors"), LoadErrors);

TArray<FMessageLogEntryInfo> AssetChecks;
EditorMessageLog::GetMessages(FName("AssetCheck"), AssetChecks);

FJsonArray LoadErrorItems;
int32 LoadErrorSevere = 0;
for (int32 Idx = 0; Idx < LoadErrors.Num(); ++Idx)
{
	FMessageLogEntryInfo Item = LoadErrors[Idx];
	if (Item.Severity == "Error")
	{
		LoadErrorSevere += 1;
	}
	if (LoadErrorItems.Num() < 40)
	{
		FJsonObject Row;
		Row.SetStringField("severity", Item.Severity);
		Row.SetStringField("text", Item.MessageText);
		Row.SetStringField("assetPath", Item.PrimaryObjectPath);
		LoadErrorItems.AddObject(Row);
	}
}

FJsonArray AssetCheckItems;
int32 AssetCheckSevere = 0;
for (int32 Idx = 0; Idx < AssetChecks.Num(); ++Idx)
{
	FMessageLogEntryInfo Item = AssetChecks[Idx];
	if (Item.Severity == "Error")
	{
		AssetCheckSevere += 1;
	}
	if (AssetCheckItems.Num() < 40)
	{
		FJsonObject Row;
		Row.SetStringField("severity", Item.Severity);
		Row.SetStringField("text", Item.MessageText);
		Row.SetStringField("assetPath", Item.PrimaryObjectPath);
		AssetCheckItems.AddObject(Row);
	}
}

FJsonObject Report;
Report.SetNumberField("loadErrorTotal", LoadErrors.Num());
Report.SetNumberField("loadErrorSevereCount", LoadErrorSevere);
Report.SetNumberField("assetCheckTotal", AssetChecks.Num());
Report.SetNumberField("assetCheckSevereCount", AssetCheckSevere);
Report.SetArrayField("loadErrors", LoadErrorItems);
Report.SetArrayField("assetChecks", AssetCheckItems);

UE_LOGFMT(LogAngelscript, Log, "Collected {} LoadErrors ({} severe) and {} AssetCheck ({} severe) entries.", LoadErrors.Num(), LoadErrorSevere, AssetChecks.Num(), AssetCheckSevere);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
