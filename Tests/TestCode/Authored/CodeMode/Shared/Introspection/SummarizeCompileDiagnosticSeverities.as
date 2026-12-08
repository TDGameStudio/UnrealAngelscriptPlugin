/**
 * @version v1
 * @summary Summarizes AngelScript compile diagnostics from UAngelscriptCompileToolset grouped by severity and failing script module.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ToolsetDiagnostics
 *
 * summarize-compile-diagnostic-severities
 */
/**
 * @begin summarize-compile-diagnostic-severities
 * @summary Queries UAngelscriptCompileToolset::GetCompileDiagnostics to tally errors, warnings, and notes per module and surface top failures.
 * @topic CodeMode
 */
TArray<FAngelscriptCompileDiagnosticEntry> Diagnostics;
UAngelscriptCompileToolset::GetCompileDiagnostics(Diagnostics);

int32 ErrorCount = 0;
int32 WarningCount = 0;
int32 NoteCount = 0;
TMap<FString, int32> ModuleErrorCounts;
FJsonArray SampleErrors;

for (int32 Index = 0; Index < Diagnostics.Num(); ++Index)
{
	FAngelscriptCompileDiagnosticEntry Diag = Diagnostics[Index];
	if (Diag.Severity == "Error")
	{
		ErrorCount += 1;
		int32 Prev = 0;
		if (ModuleErrorCounts.Contains(Diag.ModuleName))
		{
			Prev = ModuleErrorCounts[Diag.ModuleName];
		}
		ModuleErrorCounts.Add(Diag.ModuleName, Prev + 1);

		if (SampleErrors.Num() < 30)
		{
			FJsonObject Item;
			Item.SetStringField("module", Diag.ModuleName);
			Item.SetStringField("file", Diag.FilePath);
			Item.SetNumberField("line", Diag.Line);
			Item.SetNumberField("column", Diag.Column);
			Item.SetStringField("message", Diag.Message);
			SampleErrors.AddObject(Item);
		}
	}
	else if (Diag.Severity == "Warning")
	{
		WarningCount += 1;
	}
	else
	{
		NoteCount += 1;
	}
}

FJsonArray FailingModules;
for (auto& __Pair : ModuleErrorCounts)
{
	auto ModName = __Pair.Key;
	auto ModErrors = __Pair.Value;
	FJsonObject Entry;
	Entry.SetStringField("moduleName", ModName);
	Entry.SetNumberField("errorCount", ModErrors);
	FailingModules.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("totalDiagnostics", Diagnostics.Num());
Report.SetNumberField("errorCount", ErrorCount);
Report.SetNumberField("warningCount", WarningCount);
Report.SetNumberField("noteCount", NoteCount);
Report.SetArrayField("failingModules", FailingModules);
Report.SetArrayField("sampleErrors", SampleErrors);

UE_LOGFMT(LogAngelscript, Log, "Compile toolset diagnostics: {} errors, {} warnings, {} notes across {} failing modules.", ErrorCount, WarningCount, NoteCount, ModuleErrorCounts.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
